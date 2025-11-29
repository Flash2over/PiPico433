#include "socketio.h"
#include "wiznet_config.h"
#include "pico/stdlib.h"
#include <string.h>
#include <stdio.h>

static uint8_t socket_id = 0;
static bool connected = false;
static char rx_buffer[1024];
static char tx_buffer[512];

bool socketio_connect(void) {
    // Simulate socket creation and connection
    printf("Connecting to Socket.IO server %s:%d\n", SOCKETIO_SERVER, SOCKETIO_PORT);
    
    // In real implementation:
    // 1. Create TCP socket
    // 2. Connect to server
    // 3. Send HTTP upgrade request for Socket.IO
    // 4. Handle handshake
    
    sleep_ms(1000); // Simulate connection time
    
    connected = true;
    printf("Socket.IO connected!\n");
    
    // Send initial connection message
    socketio_emit("connect", "PiPico433 connected");
    
    return true;
}

void socketio_emit(const char* event, const char* data) {
    if (!connected) return;
    
    // Format Socket.IO message: 42["event","data"]
    snprintf(tx_buffer, sizeof(tx_buffer), "42[\"%s\",\"%s\"]", event, data);
    
    printf("TX: %s\n", tx_buffer);
    
    // In real implementation: send via TCP socket
}

void socketio_log(const char* message) {
    if (!connected) return;
    
    char timestamp[32];
    uint32_t time_ms = to_ms_since_boot(get_absolute_time());
    snprintf(timestamp, sizeof(timestamp), "%lu", time_ms);
    
    // Create log entry with timestamp
    snprintf(tx_buffer, sizeof(tx_buffer), 
             "42[\"log\",{\"time\":%s,\"msg\": \"%s\"}]", 
             timestamp, message);
    
    printf("LOG: %s\n", tx_buffer);
}

void socketio_handle_receive(void) {
    if (!connected) return;
    
    // Simulate receiving data
    // In real implementation: read from TCP socket
    
    // Example received message simulation
    static uint32_t last_ping = 0;
    uint32_t now = to_ms_since_boot(get_absolute_time());
    
    if (now - last_ping > 25000) { // Every 25 seconds
        strcpy(rx_buffer, "2"); // Ping frame
        printf("RX: %s (ping)\n", rx_buffer);
        
        // Respond with pong
        printf("TX: 3 (pong)\n");
        
        last_ping = now;
    }
}

bool socketio_is_connected(void) {
    return connected;
}

void socketio_disconnect(void) {
    if (connected) {
        socketio_emit("disconnect", "PiPico433 disconnecting");
        connected = false;
        printf("Socket.IO disconnected\n");
    }
}