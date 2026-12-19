// 
//=========================================================================
//
//  Filename: functions.c
//  
//  Description:
//
//    Version:  1.0
//    Created:  04/29/2018 09:14:30 P.M.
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

#include "functions.h"
#include "strnormalize.h"
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>


static char* get_md5_digest(const char *str, size_t length)
{
  static md5_byte_t digest[16];

  md5_state_t state;
  md5_init(&state);
  md5_init(&state);
  md5_append(&state, (const md5_byte_t *)str, length);
  md5_finish(&state, digest);

  return (char*)digest;
}

uint8_t
*calculate_the_eap_md5_value_in_response_md5_challenge_frame(
  const uint8_t id, const uint8_t *eap_request_md5_chag_value, unsigned int eap_md5_value_size)
{
  extern char *password;
  extern unsigned int password_length;
  uint8_t *uint8_type_calculation_result;
  char *md5_algo_input_array, *calculation_result;
  unsigned int i = 0;
  unsigned int md5_algo_input_array_length = sizeof(id) + password_length + eap_md5_value_size;

  md5_algo_input_array = (char *)malloc(md5_algo_input_array_length * sizeof(char));
  calculation_result = (char*)malloc(eap_md5_value_size * sizeof(char));
  uint8_type_calculation_result = (uint8_t *)malloc(
                                    eap_md5_value_size * sizeof(uint8_t));
  memset(md5_algo_input_array, 0, md5_algo_input_array_length);
  memset(calculation_result, 0, eap_md5_value_size);
  memset(uint8_type_calculation_result, 0, eap_md5_value_size);

  memcpy(md5_algo_input_array, &id, sizeof(id)); // cp id to input array
  memcpy((md5_algo_input_array + sizeof(id)), password, password_length); // cp password to input array
  memcpy(md5_algo_input_array + sizeof(id) + password_length,
         eap_request_md5_chag_value, eap_md5_value_size); // cp eap_request_md5_chag_value to input array

  // use the funciton get_md5_digest to calculate the EAP-MD5 Value in eap_response_md5_chag frame
  memcpy(calculation_result, get_md5_digest(md5_algo_input_array,
         md5_algo_input_array_length), eap_md5_value_size);

  // transfer the char* type result to uint8_t* type
  memcpy(uint8_type_calculation_result, calculation_result, eap_md5_value_size);

#if defined(DEBUG)
  fprintf(stdout, "md5 result == ");
  for(i = 0; i < eap_md5_value_size; i++) {
    fprintf(stdout, "%02X ", uint8_type_calculation_result[i]);

  }
#endif

  free(md5_algo_input_array);
  free(calculation_result);

  return uint8_type_calculation_result;
}



//------function----------------------------------------------------------
// name: 
//    code_convert
// description:
//    字符串编码转换
//------------------------------------------------------------------------
int code_convert(char *from_charset, char *to_charset,
             char *inbuf, size_t inlen, char *outbuf, size_t outlen)
{
  iconv_t cd;
  // 此处错误处理很重要, 否则交叉编译到路由器运行出现Bus error
  if((cd = iconv_open(to_charset,from_charset)) == (iconv_t)-1)
    return -1;

  if (cd==0)
    return -1;
  memset(outbuf,0,outlen);

  if (iconv (cd, &inbuf, &inlen, &outbuf, &outlen) == (size_t)-1)
    return -1;
  iconv_close(cd);
  return 0;
}

//added to convert GBK to utf-8
static char *gbk2utf(char *gbksrc, size_t gbklen)	/* GBK转UTF－8 */
{
    /* GBK一汉字俩字节，UTF-8一汉字3字节，二者ASCII字符均一字节
         所以这样申请是足够的了，要记得释放 */
    str_normalize_init();

    unsigned int utf8len = gbklen * 3 + 1;
    char *utf8dst = (char *)malloc(utf8len);

    memset(utf8dst,0,utf8len);

    char *temp=(char *)malloc(gbklen+5);
    memset(temp, 0, gbklen+5);
    memcpy(temp,gbksrc,gbklen);
    gbksrc = temp;
    gbklen = strlen(gbksrc);

    gbk_to_utf8(gbksrc, gbklen, &utf8dst, &utf8len);

    free(temp);

    return utf8dst;
}

static void print_message(const char *label, const uint8_t *data, size_t length)
{
  if (!length) return;
  char *message = gbk2utf((char *)data, length);
  if (*message) printf(">>%s: %s\n", label, message);
  free(message);
}

void print_server_info(const uint8_t *frame, size_t length)
{
  if (length < 28) return;
  size_t message = frame[26] * 256u + frame[27];
  if (28 + message > length) return;
  print_message("Ruijie 通知", frame + 28, message);

  size_t padding = 32 + message;
  if (padding + 2 > length) return;
  size_t account = padding + 2 + frame[padding] * 256u + frame[padding + 1] + 27;
  if (account + 8 > length) return;
  size_t size = frame[account + 7];
  if (account + 8 + size <= length)
    print_message("账户信息", frame + account + 8, size);
}

void prepare_midnight_relogin(void)
{
  extern unsigned int midnight, midnight_mode_change_tail_data;
  extern char *user_input_ipaddr, *user_input_mask, *service_company;
  midnight = 0;
  midnight_mode_change_tail_data = 1;
  user_input_ipaddr = NULL;
  user_input_mask = NULL;
  service_company = "1";
  init_login_config();
}

int LockRegister(int fd, int cmd, int type, off_t offset, int whence, off_t len)
{
  struct flock lock;

  lock.l_type = type;  // F_RDLCK, F_WRLCK, F_UNLCK
  lock.l_start = offset;  // byte offset, relative to l_whence
  lock.l_whence = whence;  // SEEK_SET, SEEK_CUR, SEEK_END
  lock.l_len = len;  // #bytes (0 means to EOF)

  return(fcntl(fd, cmd, &lock)); // manipulate file descriptor
}


//------function----------------------------------------------------------
// name: 
//    LockTest
// description:
//    检测当前是否有 jmuSupplicant 实例正在运行
//------------------------------------------------------------------------
pid_t LockTest(int fd, int type, off_t offset, int whence, off_t len)
{
  struct flock lock;

  lock.l_type = type;  // F_RDLCK or F_WRLCK
  lock.l_start = offset;  // byte offset, relative to l_whence
  lock.l_whence = whence;  // SEEK_SET, SEEK_CUR, SEEK_END
  lock.l_len = len;  // #bytes (0 means to EOF)

  if (fcntl(fd, F_GETLK, &lock) < 0) {
    fprintf(stderr, "fcntl error\n");
    exit(EXIT_FAILURE);
  }

  if (lock.l_type == F_UNLCK)
    return 0;  // false, region isn't locked by another proc
  return lock.l_pid;  // true, return pid of lock owner
}


//------function----------------------------------------------------------
// name: 
//    KillJMUSupplicant
// description:
//    杀死 jmuSupplicant 后台运行的进程
//------------------------------------------------------------------------
int KillJMUSupplicant(int exit_flag, int fd, int type, off_t offset, int whence, off_t len)
{
  pid_t pid;
  if(exit_flag) {
    pid = LockTest(fd, type, offset, whence, len);
    if(pid > 0) {
      kill(pid, SIGKILL);
      CleanMemory();
    }
  }

  return 0;
}

//------function----------------------------------------------------------
// name: 
//    initiative_exit_program_with_already_running_check
// description:
//    用户请求杀死 jmuSupplicant 后台运行的进程
//    根据锁文件判断 jmuSupplicant 的运行状态并输出到控制台
//------------------------------------------------------------------------
int initiative_exit_program_with_already_running_check(int exit_flag, int fd, pid_t pid)
{
  if(exit_flag) {
    if(pid > 0) {
      KillJMUSupplicant(exit_flag, fd, F_WRLCK, 0, SEEK_SET, 0);
      fprintf(stdout, "Success kill the process\n");

      exit(EXIT_SUCCESS);
    } else {
      fprintf(stdout, "The process is not running\n");

      exit(EXIT_SUCCESS);
    }
  } else {
    if(pid > 0) {
      fprintf(stdout, "The process is running on background\n");

      exit(EXIT_SUCCESS);
    }
  }

  return 0;
}

//------function----------------------------------------------------------
// name: 
//    CleanMemory
// description:
//    释放内存
//------------------------------------------------------------------------
static int CleanMemory()
{
  extern char *username;
  extern char *password;
  extern char *user_input_gateway; // 由用户设定的四个报文参数
  extern char *user_input_dns;   // numbers-and-dots dns notation by user input
  extern char *user_input_ipaddr;   // numbers-and-dots ip notation by user input
  extern char *user_input_mask;   // number-and-dots mask notation by user input
  extern char *service_company; // login service name

/*
  if(username != NULL)
    free(username);
  if(password != NULL)
    free(password);
  if(user_input_gateway != NULL)
    free(user_input_gateway);
  if(user_input_dns != NULL)
    free(user_input_dns);
  if(user_input_ipaddr != NULL)
    free(user_input_ipaddr);
  if(user_input_mask != NULL)
    free(user_input_mask);
  if(service_company != NULL)
    free(service_company);
*/
  return 0;
}

