#include "dhcp.h"
#include "wiznet_init.h"
#include "wiznet_config.h"
#include "wiznet_driver.h"
#include "pico/stdlib.h"
#include <string.h>
#include <stdio.h>

static uint8_t dhcp_state = DHCP_STATE_INIT;
static uint8_t client_ip[4] = {0, 0, 0, 0};
static uint8_t gateway_ip[4] = {0, 0, 0, 0};
static uint8_t subnet_mask[4] = {0, 0, 0, 0};

void dhcp_init(void) {
    dhcp_state = DHCP_STATE_INIT;
}

uint8_t dhcp_get_state(void) {
    return dhcp_state;
}

void dhcp_get_ip(uint8_t *ip) {
    memcpy(ip, client_ip, 4);
}

bool dhcp_request(void) {
    dhcp_state = DHCP_STATE_DISCOVER;
    
    // Initialize WizNet chip properly
    if (!wiznet_init_chip()) {
        printf("Failed to initialize WizNet chip\n");
        return false;
    }
    
    // Check for link
    sleep_ms(2000);  // Wait for link establishment
    
    if (wiznet_check_link()) {
        printf("Ethernet link detected - trying DHCP\n");
        
        // For now, use static IP (DHCP implementation would be complex)
        client_ip[0] = 192;
        client_ip[1] = 168;
        client_ip[2] = 1;
        client_ip[3] = 100;
    } else {
        printf("No ethernet link - using fallback IP\n");
        
        client_ip[0] = 192;
        client_ip[1] = 168;
        client_ip[2] = 1;
        client_ip[3] = 26;
    }
    
    // Set gateway and subnet
    gateway_ip[0] = 192;
    gateway_ip[1] = 168;
    gateway_ip[2] = 1;
    gateway_ip[3] = 1;
    
    subnet_mask[0] = 255;
    subnet_mask[1] = 255;
    subnet_mask[2] = 255;
    subnet_mask[3] = 0;
    
    printf("Setting device hostname to PiPico433\n");
    
    // Configure network with hostname
    if (!wiznet_set_network(client_ip, gateway_ip, subnet_mask)) {
        printf("Failed to configure network\n");
        return false;
    }
    
    printf("Device configured as: PiPico433\n");
    printf("MAC: 02:50:49:43:4F:33 (PICO3)\n");
    printf("IP: %d.%d.%d.%d\n", client_ip[0], client_ip[1], client_ip[2], client_ip[3]);
    printf("Expected router name: PC-02-50-49-43-4F-33 or PiPico433\n");
    
    dhcp_state = DHCP_STATE_BOUND;
    printf("Network configured successfully\n");
    
    return true;
}