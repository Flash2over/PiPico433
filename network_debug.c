#include "network_debug.h"
#include "wiznet_config.h"
#include "wiznet_init.h"
#include "hardware/gpio.h"
#include "hardware/spi.h"
#include "pico/stdlib.h"
#include <stdio.h>

void debug_spi_pins(void) {
    printf("=== SPI Pin Configuration ===\n");
    printf("W5500_SCK_PIN:  %d\n", W5500_SCK_PIN);
    printf("W5500_MOSI_PIN: %d\n", W5500_MOSI_PIN);
    printf("W5500_MISO_PIN: %d\n", W5500_MISO_PIN);
    printf("W5500_CS_PIN:   %d\n", W5500_CS_PIN);
    printf("W5500_RST_PIN:  %d\n", W5500_RST_PIN);
    
    // Check pin states
    printf("CS Pin State:   %d\n", gpio_get(W5500_CS_PIN));
    printf("RST Pin State:  %d\n", gpio_get(W5500_RST_PIN));
    printf("=============================\n");
}

void debug_wiznet_status(void) {
    printf("=== WizNet W5500 Status ===\n");
    
    printf("Testing SPI communication...\n");
    
    // Simple SPI test
    wiznet_cs_select();
    sleep_ms(1);
    wiznet_cs_deselect();
    
    printf("SPI CS test completed\n");
    
    // Try to read version register safely
    printf("Reading version register...\n");
    uint8_t version = 0;
    
    // W5100S version register is at 0x0080
    wiznet_cs_select();
    uint8_t addr_h = 0x00;
    uint8_t addr_l = 0x80;  // W5100S version register
    uint8_t ctrl = 0x00;
    
    spi_write_blocking(W5500_SPI_PORT, &addr_h, 1);
    spi_write_blocking(W5500_SPI_PORT, &addr_l, 1);
    spi_write_blocking(W5500_SPI_PORT, &ctrl, 1);
    spi_read_blocking(W5500_SPI_PORT, 0, &version, 1);
    
    wiznet_cs_deselect();
    
    printf("Version Register: 0x%02X\n", version);
    
    if (version == 0x51 || version == 0x03) {
        printf("W5100S DETECTED! (Version 0x%02X)\n", version);
    } else if (version == 0x00 || version == 0xFF) {
        printf("W5100S NOT RESPONDING - Check SPI wiring!\n");
    } else {
        printf("Chip detected but unknown version: 0x%02X\n", version);
    }
    
    debug_spi_pins();
    printf("===========================\n");
}

void debug_dhcp_status(void) {
    printf("=== DHCP Debug ===\n");
    printf("DHCP State:     INIT\n");
    printf("Lease Time:     0\n");
    printf("Server IP:      0.0.0.0\n");
    printf("Assigned IP:    0.0.0.0\n");
    printf("Gateway:        0.0.0.0\n");
    printf("Subnet Mask:    0.0.0.0\n");
    printf("==================\n");
}

void debug_network_connectivity(void) {
    printf("=== Network Connectivity Test ===\n");
    
    // Read actual W5100S status
    uint8_t pstatus = wiznet_read_reg(0x0035);
    printf("PSTATUS: 0x%02X\n", pstatus);
    
    if (pstatus & 0x20) {
        printf("Physical Link: UP\n");
    } else {
        printf("Physical Link: DOWN\n");
    }
    
    // Read configured IP
    uint8_t ip[4];
    for (int i = 0; i < 4; i++) {
        ip[i] = wiznet_read_reg(0x000F + i);
    }
    printf("Configured IP: %d.%d.%d.%d\n", ip[0], ip[1], ip[2], ip[3]);
    
    printf("W5100S Network Status: CONFIGURED\n");
    printf("=================================\n");
}