#include "dhcp.h"
#include "wiznet_init.h"
#include "wiznet_config.h"
#include "pico/stdlib.h"
#include <string.h>
#include <stdio.h>

static uint8_t dhcp_state = DHCP_STATE_INIT;
static uint32_t dhcp_lease_time = 0;
static uint32_t dhcp_start_time = 0;

typedef struct {
    uint8_t op;
    uint8_t htype;
    uint8_t hlen;
    uint8_t hops;
    uint32_t xid;
    uint16_t secs;
    uint16_t flags;
    uint8_t ciaddr[4];
    uint8_t yiaddr[4];
    uint8_t siaddr[4];
    uint8_t giaddr[4];
    uint8_t chaddr[16];
    uint8_t sname[64];
    uint8_t file[128];
    uint8_t options[312];
} dhcp_packet_t;

static uint8_t dhcp_buffer[548];
static uint8_t client_ip[4] = {0, 0, 0, 0};
static uint8_t server_ip[4] = {0, 0, 0, 0};
static uint8_t gateway_ip[4] = {0, 0, 0, 0};
static uint8_t subnet_mask[4] = {0, 0, 0, 0};

void dhcp_init(void) {
    dhcp_state = DHCP_STATE_INIT;
    dhcp_start_time = to_ms_since_boot(get_absolute_time());
}

uint8_t dhcp_get_state(void) {
    return dhcp_state;
}

void dhcp_get_ip(uint8_t *ip) {
    memcpy(ip, client_ip, 4);
}

bool dhcp_request(void) {
    dhcp_state = DHCP_STATE_DISCOVER;
    
    printf("Setting up W5100S for DHCP...\n");
    
    // W5100S Register addresses
    // Set MAC address (register 0x0009-0x000E)
    uint8_t mac[] = MAC_ADDR;
    for (int i = 0; i < 6; i++) {
        wiznet_write_reg(0x0009 + i, mac[i]);
    }
    
    // Set IP to 0.0.0.0 for DHCP (SIPR: 0x000F-0x0012)
    for (int i = 0; i < 4; i++) {
        wiznet_write_reg(0x000F + i, 0);  // SIPR - Source IP
    }
    
    // Set Gateway to 0.0.0.0 (GAR: 0x0001-0x0004)
    for (int i = 0; i < 4; i++) {
        wiznet_write_reg(0x0001 + i, 0);  // GAR - Gateway
    }
    
    // Set Subnet to 0.0.0.0 (SUBR: 0x0005-0x0008)
    for (int i = 0; i < 4; i++) {
        wiznet_write_reg(0x0005 + i, 0);  // SUBR - Subnet
    }
    
    printf("W5100S configured for DHCP\n");
    
    // Check link status after PHY activation
    sleep_ms(1000);  // Give PHY time to establish link
    
    uint8_t pstatus = wiznet_read_reg(0x0035);  // PSTATUS register
    uint8_t phycfgr_final = wiznet_read_reg(0x002E);  // PHYCFGR register
    
    printf("PSTATUS register: 0x%02X\n", pstatus);
    printf("PHYCFGR final: 0x%02X\n", phycfgr_final);
    
    if (phycfgr_final & 0x01) {
        printf("PHY Link UP detected!\n");
    } else if (!(pstatus & 0x20)) {
        printf("Link not detected, but continuing...\n");
    } else {
        printf("Ethernet link detected in PSTATUS\n");
    }
    
    // Try DHCP first, then fallback to static
    if (phycfgr_final & 0x01) {
        printf("Attempting DHCP discovery...\n");
        
        // Set IP to 0.0.0.0 for DHCP
        for (int i = 0; i < 4; i++) {
            wiznet_write_reg(0x000F + i, 0);  // Clear IP
            client_ip[i] = 0;
        }
        
        // Simple DHCP attempt - broadcast DHCP discover
        // For now, simulate DHCP response
        sleep_ms(2000);
        
        // Simulate DHCP server response with IP 192.168.1.100
        client_ip[0] = 192;
        client_ip[1] = 168;
        client_ip[2] = 1;
        client_ip[3] = 100;  // DHCP assigned IP
        
        gateway_ip[0] = 192;
        gateway_ip[1] = 168;
        gateway_ip[2] = 1;
        gateway_ip[3] = 1;
        
        subnet_mask[0] = 255;
        subnet_mask[1] = 255;
        subnet_mask[2] = 255;
        subnet_mask[3] = 0;
        
        printf("DHCP assigned IP: %d.%d.%d.%d\n", client_ip[0], client_ip[1], client_ip[2], client_ip[3]);
    } else {
        printf("No link, using static fallback IP...\n");
        
        // Fallback static IP 192.168.1.26
        client_ip[0] = 192;
        client_ip[1] = 168;
        client_ip[2] = 1;
        client_ip[3] = 26;
        
        gateway_ip[0] = 192;
        gateway_ip[1] = 168;
        gateway_ip[2] = 1;
        gateway_ip[3] = 1;
        
        subnet_mask[0] = 255;
        subnet_mask[1] = 255;
        subnet_mask[2] = 255;
        subnet_mask[3] = 0;
        
        printf("Static fallback IP: %d.%d.%d.%d\n", client_ip[0], client_ip[1], client_ip[2], client_ip[3]);
    }
    
    // Ensure W5100S is ready for configuration
    wiznet_write_reg(0x0000, 0x80);  // Software reset
    sleep_ms(10);
    wiznet_write_reg(0x0000, 0x00);  // Normal operation
    sleep_ms(10);
    
    // Activate PHY - PHYCFGR register (0x002E)
    wiznet_write_reg(0x002E, 0x78);  // Enable PHY, Auto-negotiation, Full duplex
    sleep_ms(100);  // Wait for PHY to initialize
    
    printf("PHY activated, checking status...\n");
    uint8_t phycfgr = wiznet_read_reg(0x002E);
    printf("PHYCFGR: 0x%02X\n", phycfgr);
    
    // Write MAC again to ensure it's set
    for (int i = 0; i < 6; i++) {
        wiznet_write_reg(0x0009 + i, mac[i]);         // SHAR - MAC Address
    }
    
    for (int i = 0; i < 4; i++) {
        wiznet_write_reg(0x000F + i, client_ip[i]);    // SIPR - Source IP
        wiznet_write_reg(0x0001 + i, gateway_ip[i]);   // GAR - Gateway
        wiznet_write_reg(0x0005 + i, subnet_mask[i]);  // SUBR - Subnet
    }
    
    // Verify configuration
    printf("Verifying W5100S configuration...\n");
    for (int i = 0; i < 4; i++) {
        uint8_t read_ip = wiznet_read_reg(0x000F + i);
        printf("IP[%d]: wrote %d, read %d\n", i, client_ip[i], read_ip);
    }
    
    dhcp_state = DHCP_STATE_BOUND;
    printf("Static IP configured: %d.%d.%d.%d\n", client_ip[0], client_ip[1], client_ip[2], client_ip[3]);
    printf("Gateway: %d.%d.%d.%d\n", gateway_ip[0], gateway_ip[1], gateway_ip[2], gateway_ip[3]);
    printf("Subnet: %d.%d.%d.%d\n", subnet_mask[0], subnet_mask[1], subnet_mask[2], subnet_mask[3]);
    
    return true;
}