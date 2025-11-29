#ifndef WIZNET_SOCKET_H
#define WIZNET_SOCKET_H

#include <stdint.h>
#include <stdbool.h>

bool wiznet_socket_send_data(int sock, const uint8_t* data, uint16_t len);
uint16_t wiznet_socket_recv_data(int sock, uint8_t* buffer, uint16_t max_len);
bool wiznet_socket_connected(int sock);

#endif