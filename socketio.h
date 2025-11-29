#ifndef SOCKETIO_H
#define SOCKETIO_H

#include <stdbool.h>

bool socketio_connect(void);
void socketio_emit(const char* event, const char* data);
void socketio_log(const char* message);
void socketio_handle_receive(void);
bool socketio_is_connected(void);
void socketio_disconnect(void);

#endif