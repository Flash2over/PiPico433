#include "websocket_client.h"
#include "wiznet_init.h"
#include "pico/stdlib.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static int ws_socket = -1;
static bool ws_connected = false;

// Base64 encode for WebSocket key
static void base64_encode(const uint8_t* input, int len, char* output) {
    const char* chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    int i, j = 0;
    for (i = 0; i < len; i += 3) {
        uint32_t val = (input[i] << 16) | ((i+1 < len ? input[i+1] : 0) << 8) | (i+2 < len ? input[i+2] : 0);
        output[j++] = chars[(val >> 18) & 63];
        output[j++] = chars[(val >> 12) & 63];
        output[j++] = i+1 < len ? chars[(val >> 6) & 63] : '=';
        output[j++] = i+2 < len ? chars[val & 63] : '=';
    }
    output[j] = 0;
}

// Create WebSocket frame
static int ws_create_frame(const char* payload, uint8_t* frame) {
    int len = strlen(payload);
    int frame_len = 0;
    
    // FIN=1, RSV=000, Opcode=0001 (text frame)
    frame[0] = 0x81;
    frame_len = 1;
    
    // Payload length with MASK=1
    if (len < 126) {
        frame[1] = 0x80 | len;
        frame_len = 2;
    } else if (len < 65536) {
        frame[1] = 0x80 | 126;
        frame[2] = (len >> 8) & 0xFF;
        frame[3] = len & 0xFF;
        frame_len = 4;
    }
    
    // Fixed masking key
    uint8_t mask[4] = {0xAB, 0xCD, 0xEF, 0x12};
    frame[frame_len] = mask[0];
    frame[frame_len + 1] = mask[1];
    frame[frame_len + 2] = mask[2];
    frame[frame_len + 3] = mask[3];
    frame_len += 4;
    
    // Apply mask to payload
    for (int i = 0; i < len; i++) {
        frame[frame_len + i] = (uint8_t)payload[i] ^ mask[i % 4];
    }
    frame_len += len;
    
    return frame_len;
}

bool ws_connect(const char* server_ip, uint16_t port, const char* path, const char* client_id) {
    if (ws_connected) return true;
    
    // Close any existing connection
    wiznet_write_reg(0x0401, 0x10); // CLOSE
    sleep_ms(100);
    
    // Parse IP
    uint8_t ip[4];
    sscanf(server_ip, "%hhu.%hhu.%hhu.%hhu", &ip[0], &ip[1], &ip[2], &ip[3]);
    
    // Configure socket for TCP
    wiznet_write_reg(0x0400, 0x01); // TCP mode
    wiznet_write_reg(0x0404, 0x1F); // Source port high
    wiznet_write_reg(0x0405, 0x90); // Source port low
    wiznet_write_reg(0x0401, 0x01); // OPEN
    
    sleep_ms(50);
    
    // Connect to server
    wiznet_write_reg(0x040C, ip[0]);
    wiznet_write_reg(0x040D, ip[1]);
    wiznet_write_reg(0x040E, ip[2]);
    wiznet_write_reg(0x040F, ip[3]);
    wiznet_write_reg(0x0410, (port >> 8) & 0xFF);
    wiznet_write_reg(0x0411, port & 0xFF);
    wiznet_write_reg(0x0401, 0x04); // CONNECT
    
    // Wait for connection with timeout
    for (int i = 0; i < 30; i++) {
        uint8_t status = wiznet_read_reg(0x0403);
        if (status == 0x17) break;
        if (status == 0x00 || status == 0x1C) return false; // Failed
        sleep_ms(100);
    }
    
    if (wiznet_read_reg(0x0403) != 0x17) return false;
    
    // Simple handshake
    char handshake[256];
    int len = snprintf(handshake, sizeof(handshake),
        "GET %s?clientId=%s HTTP/1.1\r\n"
        "Host: %s:%d\r\n"
        "Upgrade: websocket\r\n"
        "Connection: Upgrade\r\n"
        "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n"
        "Sec-WebSocket-Version: 13\r\n\r\n",
        path, client_id, server_ip, port);
    
    // Send handshake
    uint16_t wr_ptr = (wiznet_read_reg(0x0424) << 8) | wiznet_read_reg(0x0425);
    for (int i = 0; i < len; i++) {
        wiznet_write_reg(0x4000 + ((wr_ptr + i) & 0x1FFF), handshake[i]);
    }
    wiznet_write_reg(0x0424, ((wr_ptr + len) >> 8) & 0xFF);
    wiznet_write_reg(0x0425, (wr_ptr + len) & 0xFF);
    wiznet_write_reg(0x0401, 0x20); // SEND
    
    sleep_ms(1000);
    
    // Check response
    uint16_t recv_size = (wiznet_read_reg(0x0426) << 8) | wiznet_read_reg(0x0427);
    if (recv_size > 0) {
        char response[128];
        uint16_t rd_ptr = (wiznet_read_reg(0x0428) << 8) | wiznet_read_reg(0x0429);
        
        int read_len = recv_size > 127 ? 127 : recv_size;
        for (int i = 0; i < read_len; i++) {
            response[i] = wiznet_read_reg(0x6000 + ((rd_ptr + i) & 0x1FFF));
        }
        response[read_len] = 0;
        
        wiznet_write_reg(0x0428, ((rd_ptr + recv_size) >> 8) & 0xFF);
        wiznet_write_reg(0x0429, (rd_ptr + recv_size) & 0xFF);
        wiznet_write_reg(0x0401, 0x40); // RECV
        
        if (strstr(response, "101 Switching Protocols")) {
            ws_connected = true;
            printf("WebSocket connected!\n");
            return true;
        }
    }
    
    return false;
}

bool ws_send(const char* message) {
    if (!ws_connected || !ws_is_connected()) return false;
    
    int msg_len = strlen(message);
    if (msg_len == 0 || msg_len > 200) return false;
    
    printf("WS TX: %s\n", message);
    
    // Create minimal WebSocket frame
    uint8_t frame[256];
    frame[0] = 0x81; // FIN + text
    frame[1] = 0x80 | msg_len; // MASK + length
    
    // Simple mask
    frame[2] = 0x00;
    frame[3] = 0x00; 
    frame[4] = 0x00;
    frame[5] = 0x00;
    
    // Copy message (no masking for simplicity)
    for (int i = 0; i < msg_len; i++) {
        frame[6 + i] = message[i];
    }
    
    int frame_len = 6 + msg_len;
    
    // Send directly
    uint16_t wr_ptr = (wiznet_read_reg(0x0424) << 8) | wiznet_read_reg(0x0425);
    for (int i = 0; i < frame_len; i++) {
        wiznet_write_reg(0x4000 + ((wr_ptr + i) & 0x1FFF), frame[i]);
    }
    wiznet_write_reg(0x0424, ((wr_ptr + frame_len) >> 8) & 0xFF);
    wiznet_write_reg(0x0425, (wr_ptr + frame_len) & 0xFF);
    wiznet_write_reg(0x0401, 0x20); // SEND
    
    sleep_ms(50); // Give time to send
    return true;
}

bool ws_is_connected(void) {
    if (!ws_connected) return false;
    uint8_t status = wiznet_read_reg(0x0403);
    if (status != 0x17) {
        ws_connected = false;
        return false;
    }
    return true;
}

void ws_disconnect(void) {
    if (ws_connected) {
        wiznet_write_reg(0x0401, 0x08); // DISCON
        ws_connected = false;
        printf("WebSocket disconnected\n");
    }
}