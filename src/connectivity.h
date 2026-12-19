#ifndef CONNECTIVITY_H
#define CONNECTIVITY_H

#include <time.h>

struct connectivity {
  int sockets[2];
  int pending;
  int reachable_once;
  int failures;
  time_t next_check;
  time_t cooldown;
};

extern int probe_enabled;
void reset_probe(struct connectivity *probe, time_t now);
int check_connectivity(struct connectivity *probe, const char *interface, time_t now);

#endif
