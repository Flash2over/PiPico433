#ifndef WIZNET_DRIVER_H
#define WIZNET_DRIVER_H

#include <stdint.h>
#include <stdbool.h>

// Protocol types
#define WIZNET_TCP 0x01
#define WIZNET_UDP 0x02

bool wiznet_init_chip(void);
bool wiznet_set_network(uint8_t *ip, uint8_t *gateway, uint8_t *subnet);
bool wiznet_check_link(void);
int wiznet_socket_open(uint8_t protocol, uint16_t port);
bool wiznet_socket_connect(int sock, uint8_t *dest_ip, uint16_t dest_port);

#endif