// 
//=========================================================================
//
//  Filename: eap_frames_operation.c
//  
//  Description:
//
//    Version:  1.0
//    Created:  04/29/2018 08:58:12 P.M.
//    Revision:  none
//    Compiler:  gcc
//
//    Author: codingstory, codingstory.tw@gmail.com
//    
//    1、从网络设备捕获 EAP frame
//    2、判断捕获的 Request EAP frame type。
//    3、发送与之对应的 EAP RESPONSE frame 给服务器进行后续的认证。   
//      
//  
//=========================================================================
//

#include "eap_frames_operations.h"
#include "connectivity.h"
#include <poll.h>
#include <time.h>

uint8_t eapol_start[524];  // eapol start frame
uint8_t eap_response_identity[538];
uint8_t eap_response_md5_challenge[571];
uint8_t eapol_heartbeat[45];

unsigned int midnight_mode_change_tail_data = 0;
extern NIC_STRUCT nic_info;
extern unsigned int background_running, midnight;
extern int fd;

enum { AUTH_TIMEOUT = 10, HEARTBEAT_INTERVAL = 20, MAX_RETRY_DELAY = 180 };

static const char *const stage_name[] = {
  [EAPOL_START] = "start",
  [EAP_REQUEST_IDENTITY] = "identity",
  [EAP_REQUEST_MD5_CHALLENGE] = "challenge",
  [EAP_SUCCESS] = "first heartbeat",
  [ONLINE] = "online heartbeat"
};

static time_t now_seconds(void)
{
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec;
}

static int configure_capture(pcap_t *pcap)
{
  char filter[128], error[PCAP_ERRBUF_SIZE];
  struct bpf_program program;
  const uint8_t *mac = nic_info.nic_MAC;
  snprintf(filter, sizeof filter,
           "ether proto 0x888e and ether dst %02x:%02x:%02x:%02x:%02x:%02x",
           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  if (pcap_compile(pcap, &program, filter, 1, nic_info.netmask.s_addr) < 0)
    return -1;
  int result = pcap_setfilter(pcap, &program);
  pcap_freecode(&program);
  if (result < 0) return -1;
  return pcap_setnonblock(pcap, 1, error);
}

static int send_eap_frame(pcap_t *pcap, SEND_FRAME_TYPE type, const uint8_t *frame)
{
  uint8_t *data;
  int length;
  switch (type) {
  case EAPOL_START:
    construct_eapol_start_frame(NULL);
    data = eapol_start;
    length = sizeof eapol_start;
    break;
  case EAP_REQUEST_IDENTITY:
    construct_eap_response_identity_frame(frame);
    data = eap_response_identity;
    length = sizeof eap_response_identity;
    break;
  case EAP_REQUEST_MD5_CHALLENGE:
    construct_eap_response_md5_challenge_frame(frame);
    data = eap_response_md5_challenge;
    length = sizeof eap_response_md5_challenge;
    break;
  case EAP_SUCCESS:
    construct_eapol_heartbeat_frame(frame);
    data = eapol_heartbeat;
    length = sizeof eapol_heartbeat;
    break;
  case ONLINE:
    fillEchoPacket(eapol_heartbeat);
    data = eapol_heartbeat;
    length = sizeof eapol_heartbeat;
    break;
  default:
    return -1;
  }

  int sent = pcap_inject(pcap, data, length);
  if (data != eapol_heartbeat) memset(data, 0, length);
  if (sent != length) {
    syslog(LOG_WARNING, "send failed (stage=%s, bytes=%d/%d): %s",
           stage_name[type], sent, length, pcap_geterr(pcap));
    return -1;
  }
  return 0;
}

struct session {
  SEND_FRAME_TYPE state;
  time_t deadline;
  int established;
  int retry_delay;
  struct connectivity probe;
};

static int handle_frame(struct session *s, pcap_t *pcap, const uint8_t *frame, size_t length)
{
  if (length < 22 || frame[15] != 0) return 0;
  switch (frame[18]) {
  case 1:
    if (length < 23) return 0;
    int was_online = s->state == ONLINE;
    if (frame[22] == 1)
      s->state = EAP_REQUEST_IDENTITY;
    else if (frame[22] == 4 && length >= 40 && frame[23] == 16)
      s->state = EAP_REQUEST_MD5_CHALLENGE;
    else
      return 0;
    if (was_online) syslog(LOG_NOTICE, "server requested reauthentication");
    s->deadline = now_seconds() + AUTH_TIMEOUT;
    return send_eap_frame(pcap, s->state, frame);
  case 4:
    print_server_info(frame, length);
    syslog(LOG_WARNING, "EAP Failure (stage=%s)", stage_name[s->state]);
    return -1;
  case 3:
    if (s->state == ONLINE || length < 28 || length < echo_key_offset(frame) + 4)
      return 0;
    print_server_info(frame, length);
    if (send_eap_frame(pcap, EAP_SUCCESS, frame) < 0) return -1;
    if (midnight) {
      prepare_midnight_relogin();
      return 1;
    }
    if (!s->established && background_running) {
      if (daemon(1, 0) < 0 || LockRegister(fd, F_SETLK, F_WRLCK, 0, SEEK_SET, 0) < 0) {
        syslog(LOG_ERR, "daemon or lock failed: %m");
        exit(EXIT_FAILURE);
      }
    }
    syslog(LOG_INFO, "%s on %s", s->established ? "reauthentication success" : "login success",
           nic_info.nic_name);
    s->established = 1;
    s->retry_delay = 10;
    s->state = ONLINE;
    reset_probe(&s->probe, now_seconds());
    s->deadline = now_seconds() + HEARTBEAT_INTERVAL;
  }
  return 0;
}

// Keep receiving requests while online. Drain libpcap's buffered frames before polling.
static int run_session(struct session *s, pcap_t *pcap)
{
  struct pollfd input = { .fd = pcap_get_selectable_fd(pcap), .events = POLLIN };
  s->state = EAPOL_START;
  s->deadline = now_seconds() + AUTH_TIMEOUT;
  if (send_eap_frame(pcap, EAPOL_START, NULL) < 0) return -1;

  for (;;) {
    time_t now = now_seconds();
    if (now >= s->deadline) {
      if (s->state != ONLINE) {
        syslog(LOG_WARNING, "authentication timeout (stage=%s)", stage_name[s->state]);
        return -1;
      }
      if (send_eap_frame(pcap, ONLINE, NULL) < 0) return -1;
      s->deadline = now + HEARTBEAT_INTERVAL;
    }

    if (s->state == ONLINE && check_connectivity(&s->probe, nic_info.nic_name, now) < 0)
      return -1;

    struct pcap_pkthdr *header;
    const uint8_t *frame;
    int rc = pcap_next_ex(pcap, &header, &frame);
    if (rc < 0) {
      syslog(LOG_WARNING, "capture failed: %s", pcap_geterr(pcap));
      return -1;
    }
    if (rc > 0) {
      rc = handle_frame(s, pcap, frame, header->caplen);
      if (rc != 0) return rc;
    } else {
      rc = poll(&input, 1, 1000);
      if (rc < 0 && errno == EINTR) continue;
      if (rc < 0 || (input.revents & (POLLERR | POLLHUP | POLLNVAL))) {
        syslog(LOG_WARNING, "capture interface unavailable");
        return -1;
      }
    }
  }
}

int capture_eap_frames(void)
{
  struct session s = { .retry_delay = 10 };
  unsigned attempts = 0;
  for (;;) {
    char error[PCAP_ERRBUF_SIZE];
    int result = -1;
    if (init_NIC_address(&nic_info) < 0) {
      syslog(LOG_WARNING, "cannot refresh interface %s", nic_info.nic_name);
    } else {
      pcap_t *pcap = pcap_open_live(nic_info.nic_name, SNAP_LENGTH, 0, 100, error);
      if (!pcap) {
        syslog(LOG_WARNING, "open capture failed: %s", error);
      } else {
        if (configure_capture(pcap) < 0)
          syslog(LOG_WARNING, "capture setup failed: %s", pcap_geterr(pcap));
        else
          result = run_session(&s, pcap);
        reset_probe(&s.probe, now_seconds());
        pcap_close(pcap);
      }
    }
    if (result == 1) {
      sleep(5);
      continue;
    }
    // Bound initial login attempts, but keep recovering an established session.
    if (!s.established && ++attempts >= 6) {
      syslog(LOG_ERR, "initial login failed after %u attempts", attempts);
      return EXIT_FAILURE;
    }
    syslog(LOG_NOTICE, "retry authentication in %d seconds", s.retry_delay);
    sleep(s.retry_delay);
    s.retry_delay *= 2;
    if (s.retry_delay > MAX_RETRY_DELAY) s.retry_delay = MAX_RETRY_DELAY;
  }
}
