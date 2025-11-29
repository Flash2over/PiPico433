#ifndef DHCP_H
#define DHCP_H

#include <stdint.h>
#include <stdbool.h>

#define DHCP_STATE_INIT     0
#define DHCP_STATE_DISCOVER 1
#define DHCP_STATE_OFFER    2
#define DHCP_STATE_REQUEST  3
#define DHCP_STATE_BOUND    4
#define DHCP_STATE_RENEW    5
#define DHCP_STATE_REBIND   6

void dhcp_init(void);
bool dhcp_request(void);
uint8_t dhcp_get_state(void);
void dhcp_get_ip(uint8_t *ip);

#endif