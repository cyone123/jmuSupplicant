#include "connectivity.h"
#include <arpa/inet.h>
#include <errno.h>
#include <poll.h>
#include <string.h>
#include <sys/socket.h>
#include <syslog.h>
#include <unistd.h>

int probe_enabled = 1;
static const char *targets[] = {"223.5.5.5", "119.29.29.29"};
enum { INTERVAL = 30, TIMEOUT = 3, FAILURE_LIMIT = 3, COOLDOWN = 180 };

static void close_pending(struct connectivity *probe)
{
  if (!probe->pending) return;
  for (int i = 0; i < 2; ++i)
    if (probe->sockets[i] >= 0) close(probe->sockets[i]);
  probe->pending = 0;
}

void reset_probe(struct connectivity *probe, time_t now)
{
  close_pending(probe);
  probe->failures = 0;
  probe->next_check = now + INTERVAL;
}

// Verify TCP reachability only. No DNS request or authentication data is sent.
static int start_connection(const char *interface, const char *target)
{
  struct sockaddr_in addr = { .sin_family = AF_INET, .sin_port = htons(53) };
  inet_pton(AF_INET, target, &addr.sin_addr);
  int sock = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);
  if (sock < 0) return -1;
  if (setsockopt(sock, SOL_SOCKET, SO_BINDTODEVICE, interface, strlen(interface) + 1) == 0 &&
      (connect(sock, (struct sockaddr *)&addr, sizeof addr) == 0 || errno == EINPROGRESS))
    return sock;
  close(sock);
  return -1;
}

static int record_result(struct connectivity *probe, int success, time_t now)
{
  if (success) {
    if (!probe->reachable_once || probe->failures)
      syslog(LOG_INFO, "WAN connectivity verified");
    probe->reachable_once = 1;
    probe->failures = 0;
    return 0;
  }
  if (probe->failures < FAILURE_LIMIT) {
    ++probe->failures;
    syslog(LOG_NOTICE, "WAN check failed (%d/%d)", probe->failures, FAILURE_LIMIT);
    if (!probe->reachable_once && probe->failures == FAILURE_LIMIT)
      syslog(LOG_NOTICE, "no reachable probe target yet; automatic WAN check recovery inactive");
  }
  if (!probe->reachable_once || probe->failures < FAILURE_LIMIT || now < probe->cooldown)
    return 0;
  probe->cooldown = now + COOLDOWN;
  syslog(LOG_WARNING, "WAN connectivity lost; restarting authentication");
  return -1;
}

int check_connectivity(struct connectivity *probe, const char *interface, time_t now)
{
  if (!probe_enabled) return 0;
  if (!probe->pending) {
    if (now < probe->next_check) return 0;
    for (int i = 0; i < 2; ++i)
      probe->sockets[i] = start_connection(interface, targets[i]);
    probe->pending = 1;
    probe->next_check = now + INTERVAL;
  }

  int waiting = 0;
  for (int i = 0; i < 2; ++i) {
    int sock = probe->sockets[i];
    if (sock < 0) continue;
    struct pollfd p = { .fd = sock, .events = POLLOUT };
    int error;
    socklen_t length = sizeof error;
    if (poll(&p, 1, 0) == 0) {
      waiting = 1;
    } else if ((p.revents & POLLOUT) &&
               getsockopt(sock, SOL_SOCKET, SO_ERROR, &error, &length) == 0 && !error) {
      close_pending(probe);
      return record_result(probe, 1, now);
    } else {
      close(sock);
      probe->sockets[i] = -1;
    }
  }
  if (waiting && now < probe->next_check - INTERVAL + TIMEOUT) return 0;
  close_pending(probe);
  return record_result(probe, 0, now);
}
