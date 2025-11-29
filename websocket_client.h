#ifndef WEBSOCKET_CLIENT_H
#define WEBSOCKET_CLIENT_H

#include <stdbool.h>
#include <stdint.h>

bool ws_connect(const char* server_ip, uint16_t port, const char* path, const char* client_id);
bool ws_send(const char* message);
bool ws_is_connected(void);
void ws_disconnect(void);

#endif