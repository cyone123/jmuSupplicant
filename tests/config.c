#include <assert.h>
#include "init.h"

extern char *username, *password, *service_company;
extern char *network_interface_card_name, *user_input_ipaddr, *user_input_mask;
extern uint8_t *service_name;
extern NIC_STRUCT nic_info;

int main(void)
{
  username = "test";
  password = "example";
  network_interface_card_name = "eth0";
  user_input_ipaddr = "192.0.2.10";
  user_input_mask = "255.255.255.0";
  const uint8_t *services[] = {SERVICE_EDUCATION, SERVICE_CHINA_UNICOM,
                               SERVICE_CHINA_MOBILE, SERVICE_CHINA_TELECOM};
  for (int i = 0; i < 4; ++i) {
    char option[] = {'0' + i, 0};
    service_company = option;
    init_login_config();
    for (int attempt = 0; attempt < 8; ++attempt) {
      assert(init_NIC_address(&nic_info) == 0);
      assert(nic_info.ipaddr.s_addr == inet_addr(user_input_ipaddr));
      assert(nic_info.netmask.s_addr == inet_addr(user_input_mask));
      assert(memcmp(service_name, services[i], 4) == 0);
    }
  }
  free(service_name);
}
