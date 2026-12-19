#include <assert.h>
#include <string.h>
#include "mentohust_encryption/mento_myfun.h"

int main(void)
{
  uint8_t success[256] = {0}, first[45] = {0}, next[45] = {0};
  getEchoKey(success);
  fillEchoPacket(first);
  fillEchoPacket(next);
  assert(memcmp(first, next, sizeof first) != 0);
  getEchoKey(success);
  fillEchoPacket(next);
  assert(memcmp(first, next, sizeof first) == 0);
}
