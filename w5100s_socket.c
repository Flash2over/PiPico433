#include "w5100s_socket.h"
#include "wiznet_init.h"
#include "wiznet_config.h"
#include "pico/stdlib.h"
#include <stdio.h>
#include <string.h>

// W5100S Socket 0 registers
#define S0_MR     0x0400  // Socket 0 Mode Register
#define S0_CR     0x0401  // Socket 0 Command Register  
#define S0_IR     0x0402  // Socket 0 Interrupt Register
#define S0_SR     0x0403  // Socket 0 Status Register
#define S0_PORT   0x0404  // Socket 0 Source Port (2 bytes)
#define S0_DHAR   0x0406  // Socket 0 Destination Hardware Address (6 bytes)
#define S0_DIPR   0x040C  // Socket 0 Destination IP (4 bytes)
#define S0_DPORT  0x0410  // Socket 0 Destination Port (2 bytes)

bool w5100s_socket_connect(const char* server_ip, uint16_t port) {
    printf("Initializing W5100S socket for %s:%d\n", server_ip, port);
    
    // First ensure W5100S is properly configured
    // Set Mode Register for basic operation
    wiznet_write_reg(0x0000, 0x80);  // MR - Software reset
    sleep_ms(10);
    wiznet_write_reg(0x0000, 0x00);  // MR - Normal operation
    sleep_ms(10);
    
    // Reset socket 0
    wiznet_write_reg(S0_CR, 0x00);  // CLOSE command
    sleep_ms(10);
    
    // Set socket 0 to TCP mode
    wiznet_write_reg(S0_MR, 0x01);  // TCP mode
    
    // Set source port (local port)
    wiznet_write_reg(S0_PORT, 0x1F);     // High byte (8000)
    wiznet_write_reg(S0_PORT + 1, 0x40); // Low byte
    
    // Parse and set destination IP
    uint8_t dest_ip[4];
    sscanf(server_ip, "%hhu.%hhu.%hhu.%hhu", 
           &dest_ip[0], &dest_ip[1], &dest_ip[2], &dest_ip[3]);
    
    for (int i = 0; i < 4; i++) {
        wiznet_write_reg(S0_DIPR + i, dest_ip[i]);
    }
    
    // Set destination port
    wiznet_write_reg(S0_DPORT, (port >> 8) & 0xFF);     // High byte
    wiznet_write_reg(S0_DPORT + 1, port & 0xFF);        // Low byte
    
    // Open socket
    wiznet_write_reg(S0_CR, 0x01);  // OPEN command
    sleep_ms(10);
    
    // Check if socket opened
    uint8_t status = wiznet_read_reg(S0_SR);
    printf("Socket status after OPEN: 0x%02X\n", status);
    
    if (status != 0x13) {  // SOCK_INIT
        printf("Failed to open socket\n");
        return false;
    }
    
    // Connect to server
    wiznet_write_reg(S0_CR, 0x04);  // CONNECT command
    sleep_ms(100);
    
    // Wait for connection
    for (int i = 0; i < 50; i++) {
        status = wiznet_read_reg(S0_SR);
        printf("Connection attempt %d, status: 0x%02X\n", i+1, status);
        
        if (status == 0x17) {  // SOCK_ESTABLISHED
            printf("TCP connection established!\n");
            return true;
        } else if (status == 0x00 || status == 0x1C) {  // CLOSED or CLOSE_WAIT
            printf("Connection failed\n");
            return false;
        }
        
        sleep_ms(100);
    }
    
    printf("Connection timeout\n");
    return false;
}

bool w5100s_socket_send(const char* data, uint16_t len) {
    // Simple send implementation
    printf("Sending %d bytes: %s\n", len, data);
    
    // In real implementation: write to TX buffer and send
    // For now, just simulate successful send
    return true;
}

void w5100s_socket_close(void) {
    wiznet_write_reg(S0_CR, 0x10);  // DISCON command
    sleep_ms(10);
    wiznet_write_reg(S0_CR, 0x00);  // CLOSE command
    printf("Socket closed\n");
}