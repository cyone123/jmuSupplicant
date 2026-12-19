// Replay server events without sending packets to a real network.
#include <assert.h>
#include <time.h>
#include <poll.h>
#include "eap_frames_operations.h"

static time_t elapsed;
static int sends, fail_at, daemon_calls;
static const char *events;
int fd;

static int fake_clock(clockid_t id, struct timespec *ts)
{
  assert(id == CLOCK_MONOTONIC);
  ts->tv_sec = elapsed;
  return 0;
}

static int fake_poll(struct pollfd *fds, nfds_t count, int timeout)
{
  assert(timeout == 1000);
  elapsed++;
  return 0;
}

static int inject(pcap_t *p, const void *data, size_t length)
{
  if (length == 571) {
    static const uint8_t expected[] = {27, 234, 77, 249, 180, 1, 58, 62, 252, 51, 61, 130, 29, 20, 120, 122};
    assert(!memcmp((const uint8_t *)data + 24, expected, sizeof expected));
  }
  assert(length == 524 || length == 538 || length == 571 || length == 45);
  return ++sends == fail_at ? -1 : (int)length;
}

static int receive(pcap_t *p, struct pcap_pkthdr **header, const uint8_t **data)
{
  static struct pcap_pkthdr h;
  static uint8_t frame[256];
  if (!*events) return 0;
  memset(frame, 0, sizeof frame);
  h.caplen = sizeof frame;
  *data = frame;
  *header = &h;
  switch (*events++) {
  case 'I': frame[18] = 1; frame[22] = 1; break;
  case 'M': frame[18] = 1; frame[22] = 4; frame[23] = 16;
    for (int i = 0; i < 16; ++i) frame[24 + i] = i;
    break;
  case 'S': frame[18] = 3; break;
  case 'T': frame[18] = 3; h.caplen = 22; break;
  case 'F': frame[18] = 4; h.caplen = 22; break;
  case 'X': return -1;
  default: assert(0);
  }
  return 1;
}

#define clock_gettime fake_clock
#define poll fake_poll
#define pcap_next_ex receive
#define pcap_get_selectable_fd(p) 1
#define pcap_inject inject
#define pcap_geterr(p) "test"
#define daemon(a,b) (daemon_calls++, 0)
#define LockRegister(...) 0
#include "../src/eap_frames_operations.c"

static void replay(struct session *s, const char *script, int failure, int count, int seconds)
{
  events = script;
  elapsed = sends = 0;
  fail_at = failure;
  assert(run_session(s, NULL) == -1);
  assert(!*events && sends == count && elapsed == seconds);
}

int main(void)
{
  extern char *username, *password;
  username = "123456789";
  password = "test";
  init_login_config();
  background_running = 1;
  probe_enabled = 0;
  struct session s = { .retry_delay = 80 };
  replay(&s, "T", 0, 1, 10);
  replay(&s, "I", 0, 2, 10);
  assert(!s.established);
  replay(&s, "IMSSIMSF", 0, 7, 0);
  assert(s.established && s.retry_delay == 10);
  replay(&s, "IS", 5, 5, 40);
  replay(&s, "ISX", 0, 3, 0);
  replay(&s, "I", 2, 2, 0);
  // An unavailable interface after a verified check must force a new session.
  probe_enabled = 1;
  s.probe.reachable_once = 1;
  strcpy(nic_info.nic_name, "jmu-missing");
  replay(&s, "IS", 0, 7, 90);
  assert(s.probe.cooldown == 270);
  probe_enabled = 0;
  assert(daemon_calls == 1);
  midnight = 1;
  events = "IS";
  fail_at = 0;
  assert(run_session(&s, NULL) == 1);
  assert(!midnight && midnight_mode_change_tail_data);
  replay(&s, "IMSF", 0, 4, 0);
}
