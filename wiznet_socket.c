#include "wiznet_socket.h"
#include "wiznet_init.h"
#include "pico/stdlib.h"
#include <stdio.h>
#include <string.h>

// Socket 0 TX/RX Buffer registers
#define S0_TX_FSR   0x0420  // TX Free Size Register
#define S0_TX_RD    0x0422  // TX Read Pointer
#define S0_TX_WR    0x0424  // TX Write Pointer
#define S0_RX_RSR   0x0426  // RX Received Size Register
#define S0_RX_RD    0x0428  // RX Read Pointer
#define S0_RX_WR    0x042A  // RX Write Pointer

// Buffer addresses
#define TX_BUF_BASE 0x4000
#define RX_BUF_BASE 0x6000
#define BUF_SIZE    0x2000

static int active_socket = -1;

uint16_t wiznet_read_word(uint16_t addr) {
    uint8_t high = wiznet_read_reg(addr);
    uint8_t low = wiznet_read_reg(addr + 1);
    return (high << 8) | low;
}

void wiznet_write_word(uint16_t addr, uint16_t data) {
    wiznet_write_reg(addr, (data >> 8) & 0xFF);
    wiznet_write_reg(addr + 1, data & 0xFF);
}

bool wiznet_socket_send_data(int sock, const uint8_t* data, uint16_t len) {
    if (sock != 0) return false;
    
    // Get current write pointer
    uint16_t wr_ptr = wiznet_read_word(S0_TX_WR);
    
    // Write data to TX buffer
    for (uint16_t i = 0; i < len; i++) {
        uint16_t addr = TX_BUF_BASE + ((wr_ptr + i) & (BUF_SIZE - 1));
        wiznet_write_reg(addr, data[i]);
    }
    
    // Update write pointer
    wiznet_write_word(S0_TX_WR, wr_ptr + len);
    
    // Send command
    wiznet_write_reg(0x0401, 0x20);  // SEND command
    
    // Wait for send completion
    for (int i = 0; i < 100; i++) {
        uint8_t ir = wiznet_read_reg(0x0402);  // Interrupt register
        if (ir & 0x10) {  // SEND_OK
            wiznet_write_reg(0x0402, 0x10);  // Clear interrupt
            return true;
        }
        sleep_ms(1);
    }
    
    return false;
}

uint16_t wiznet_socket_recv_data(int sock, uint8_t* buffer, uint16_t max_len) {
    if (sock != 0) return 0;
    
    // Check received data size
    uint16_t recv_size = wiznet_read_word(S0_RX_RSR);
    if (recv_size == 0) return 0;
    
    if (recv_size > max_len) recv_size = max_len;
    
    // Get read pointer
    uint16_t rd_ptr = wiznet_read_word(S0_RX_RD);
    
    // Read data from RX buffer
    for (uint16_t i = 0; i < recv_size; i++) {
        uint16_t addr = RX_BUF_BASE + ((rd_ptr + i) & (BUF_SIZE - 1));
        buffer[i] = wiznet_read_reg(addr);
    }
    
    // Update read pointer
    wiznet_write_word(S0_RX_RD, rd_ptr + recv_size);
    
    // Send RECV command
    wiznet_write_reg(0x0401, 0x40);  // RECV command
    
    return recv_size;
}

bool wiznet_socket_connected(int sock) {
    if (sock != 0) return false;
    uint8_t status = wiznet_read_reg(0x0403);  // Socket status
    return (status == 0x17);  // SOCK_ESTABLISHED
}