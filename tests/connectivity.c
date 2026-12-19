#include <assert.h>
#include "../src/connectivity.c"

int main(void)
{
  struct connectivity probe = {0};
  reset_probe(&probe, 0);
  for (int i = 1; i <= 6; ++i)
    assert(record_result(&probe, 0, 30 * i) == 0);
  assert(record_result(&probe, 1, 210) == 0);
  assert(record_result(&probe, 0, 240) == 0);
  assert(record_result(&probe, 1, 270) == 0);
  assert(record_result(&probe, 0, 300) == 0);
  assert(record_result(&probe, 0, 330) == 0);
  assert(record_result(&probe, 0, 360) == -1);
  reset_probe(&probe, 370);
  for (int i = 400; i < 540; i += 30)
    assert(record_result(&probe, 0, i) == 0);
  assert(record_result(&probe, 0, 550) == -1);

  // Simulate one established socket and an unavailable fallback.
  int pair[2];
  assert(socketpair(AF_UNIX, SOCK_STREAM, 0, pair) == 0);
  probe.pending = 1;
  probe.sockets[0] = -1;
  probe.sockets[1] = pair[0];
  assert(check_connectivity(&probe, "lo", 560) == 0);
  assert(!probe.pending && !probe.failures);
  close(pair[1]);
}
