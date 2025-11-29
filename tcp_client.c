#include "tcp_client.h"
#include "wiznet_config.h"
#include "pico/stdlib.h"
#include <string.h>
#include <stdio.h>

static uint8_t socket_id = 0;
static bool connected = false;

bool tcp_connect(const char* client_id) {
    printf("Connecting to TCP server %s:%d\n", SOCKETIO_SERVER, SOCKETIO_PORT);
    
    // TODO: Implement with WizNet W5500
    // 1. socket(socket_id, Sn_MR_TCP, 0, 0)
    // 2. connect(socket_id, server_ip, port)
    
    sleep_ms(1000);
    connected = true;
    printf("TCP connected as %s!\n", client_id);
    
    // Send registration
    char msg[256];
    snprintf(msg, sizeof(msg), 
             "{\"type\":\"register\",\"clientId\":\"%s\"}\n", 
             client_id);
    tcp_send_message(msg);
    
    return true;
}

void tcp_send_message(const char* message) {
    if (!connected) return;
    
    printf("TCP TX: %s", message);
    
    // TODO: Implement with WizNet W5500
    // send(socket_id, (uint8_t*)message, strlen(message))
}

bool tcp_is_connected(void) {
    return connected;
}

void tcp_disconnect(void) {
    if (connected) {
        // TODO: close(socket_id)
        connected = false;
        printf("TCP disconnected\n");
    }
}