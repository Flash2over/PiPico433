#ifndef W5100S_SOCKET_H
#define W5100S_SOCKET_H

#include <stdint.h>
#include <stdbool.h>

bool w5100s_socket_connect(const char* server_ip, uint16_t port);
bool w5100s_socket_send(const char* data, uint16_t len);
void w5100s_socket_close(void);

#endif