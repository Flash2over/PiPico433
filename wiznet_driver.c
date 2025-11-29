#include "wiznet_driver.h"
#include "wiznet_init.h"
#include "wiznet_config.h"
#include "pico/stdlib.h"
#include <stdio.h>
#include <string.h>

// WizNet W5100S Register Map
#define MR          0x0000  // Mode Register
#define GAR         0x0001  // Gateway Address Register
#define SUBR        0x0005  // Subnet Mask Register  
#define SHAR        0x0009  // Source Hardware Address Register
#define SIPR        0x000F  // Source IP Register
#define PHYCFGR     0x002E  // PHY Configuration Register
#define VERSIONR    0x0080  // Version Register

// Socket 0 Registers
#define S0_MR       0x0400  // Socket 0 Mode Register
#define S0_CR       0x0401  // Socket 0 Command Register
#define S0_IR       0x0402  // Socket 0 Interrupt Register
#define S0_SR       0x0403  // Socket 0 Status Register
#define S0_PORT     0x0404  // Socket 0 Source Port
#define S0_DHAR     0x0406  // Socket 0 Destination Hardware Address
#define S0_DIPR     0x040C  // Socket 0 Destination IP
#define S0_DPORT    0x0410  // Socket 0 Destination Port
#define S0_MSSR     0x0412  // Socket 0 Maximum Segment Size
#define S0_PROTO    0x0414  // Socket 0 Protocol in IP Raw Mode
#define S0_TOS      0x0415  // Socket 0 IP TOS
#define S0_TTL      0x0416  // Socket 0 IP TTL

bool wiznet_init_chip(void) {
    printf("Initializing WizNet W5100S...\n");
    
    // Software reset
    wiznet_write_reg(MR, 0x80);
    sleep_ms(100);
    
    // Check if chip responds
    uint8_t version = wiznet_read_reg(VERSIONR);
    printf("WizNet Version: 0x%02X\n", version);
    
    if (version != 0x51 && version != 0x03) {
        printf("WizNet chip not detected!\n");
        return false;
    }
    
    // Configure PHY with force settings
    printf("Configuring PHY...\n");
    wiznet_write_reg(PHYCFGR, 0x00);  // Reset PHY
    sleep_ms(100);
    wiznet_write_reg(PHYCFGR, 0x78);  // Enable PHY, auto-negotiation
    sleep_ms(500);
    wiznet_write_reg(PHYCFGR, 0x7A);  // Force 100Mbps Full Duplex
    sleep_ms(1000);
    
    uint8_t phy_status = wiznet_read_reg(PHYCFGR);
    printf("PHY Status: 0x%02X\n", phy_status);
    
    if (phy_status & 0x01) {
        printf("PHY Link UP!\n");
    } else {
        printf("PHY Link DOWN - trying different settings\n");
        // Try 10Mbps
        wiznet_write_reg(PHYCFGR, 0x72);  // 10Mbps Full Duplex
        sleep_ms(1000);
        phy_status = wiznet_read_reg(PHYCFGR);
        printf("PHY Status (10Mbps): 0x%02X\n", phy_status);
    }
    
    // Set MAC address
    uint8_t mac[] = MAC_ADDR;
    for (int i = 0; i < 6; i++) {
        wiznet_write_reg(SHAR + i, mac[i]);
    }
    
    printf("WizNet initialized successfully\n");
    return true;
}

bool wiznet_set_network(uint8_t *ip, uint8_t *gateway, uint8_t *subnet) {
    printf("Setting network configuration...\n");
    
    // Set IP address
    for (int i = 0; i < 4; i++) {
        wiznet_write_reg(SIPR + i, ip[i]);
    }
    
    // Set gateway
    for (int i = 0; i < 4; i++) {
        wiznet_write_reg(GAR + i, gateway[i]);
    }
    
    // Set subnet mask
    for (int i = 0; i < 4; i++) {
        wiznet_write_reg(SUBR + i, subnet[i]);
    }
    
    // Verify configuration
    printf("Network configured: ");
    for (int i = 0; i < 4; i++) {
        uint8_t read_ip = wiznet_read_reg(SIPR + i);
        printf("%d", read_ip);
        if (i < 3) printf(".");
    }
    printf("\n");
    
    return true;
}

bool wiznet_check_link(void) {
    uint8_t phycfgr = wiznet_read_reg(PHYCFGR);
    printf("Link check - PHYCFGR: 0x%02X\n", phycfgr);
    
    // Try to force link up if down
    if (!(phycfgr & 0x01)) {
        printf("Forcing PHY reset and reconfiguration...\n");
        wiznet_write_reg(PHYCFGR, 0x80);  // PHY reset
        sleep_ms(100);
        wiznet_write_reg(PHYCFGR, 0x78);  // Auto-negotiation
        sleep_ms(2000);  // Longer wait
        
        phycfgr = wiznet_read_reg(PHYCFGR);
        printf("After reset - PHYCFGR: 0x%02X\n", phycfgr);
    }
    
    return (phycfgr & 0x01) != 0;  // Link status bit
}

int wiznet_socket_open(uint8_t protocol, uint16_t port) {
    printf("Opening socket (protocol: %d, port: %d)\n", protocol, port);
    
    // Close socket first
    wiznet_write_reg(S0_CR, 0x00);  // CLOSE
    sleep_ms(10);
    
    // Set protocol (TCP = 0x01, UDP = 0x02)
    wiznet_write_reg(S0_MR, protocol);
    
    // Set source port
    wiznet_write_reg(S0_PORT, (port >> 8) & 0xFF);
    wiznet_write_reg(S0_PORT + 1, port & 0xFF);
    
    // Open socket
    wiznet_write_reg(S0_CR, 0x01);  // OPEN
    sleep_ms(10);
    
    // Check status
    uint8_t status = wiznet_read_reg(S0_SR);
    printf("Socket status: 0x%02X\n", status);
    
    if (status == 0x13) {  // SOCK_INIT for TCP
        return 0;  // Socket 0 opened successfully
    }
    
    return -1;  // Failed
}

bool wiznet_socket_connect(int sock, uint8_t *dest_ip, uint16_t dest_port) {
    printf("Connecting to %d.%d.%d.%d:%d\n", 
           dest_ip[0], dest_ip[1], dest_ip[2], dest_ip[3], dest_port);
    
    // Set destination IP
    for (int i = 0; i < 4; i++) {
        wiznet_write_reg(S0_DIPR + i, dest_ip[i]);
    }
    
    // Set destination port
    wiznet_write_reg(S0_DPORT, (dest_port >> 8) & 0xFF);
    wiznet_write_reg(S0_DPORT + 1, dest_port & 0xFF);
    
    // Connect
    wiznet_write_reg(S0_CR, 0x04);  // CONNECT
    
    // Wait for connection
    for (int i = 0; i < 100; i++) {
        uint8_t status = wiznet_read_reg(S0_SR);
        printf("Connection attempt %d, status: 0x%02X\n", i+1, status);
        
        if (status == 0x17) {  // SOCK_ESTABLISHED
            printf("TCP connection established!\n");
            return true;
        } else if (status == 0x00 || status == 0x1C) {  // CLOSED
            printf("Connection failed\n");
            return false;
        }
        
        sleep_ms(100);
    }
    
    printf("Connection timeout\n");
    return false;
}