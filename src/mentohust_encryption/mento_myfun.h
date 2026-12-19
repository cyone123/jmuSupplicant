#ifndef MENTO_MYFUN_
#define MENTO_MYFUN_

#include <sys/types.h>
#include <arpa/inet.h>


static inline unsigned echo_key_offset(const uint8_t *frame)
{
  return 0x1c + frame[0x1b] + 0x69 + 24;
}

extern void getEchoKey(const uint8_t *capBuf);
static u_char encode(u_char base);	/* 算法，将一个字节的8位颠倒并取反 */
extern void fillEchoPacket(uint8_t *echoBuf);
static u_char encode(u_char base);	/* 算法，将一个字节的8位颠倒并取反 */
extern u_char *encodeIP(u_int32_t ip);

#endif
