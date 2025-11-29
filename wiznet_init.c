#include "wiznet_init.h"
#include "wiznet_config.h"
#include "hardware/spi.h"
#include "hardware/gpio.h"
#include "pico/stdlib.h"
#include <stdio.h>

void wiznet_spi_init(void) {
    // Initialize SPI
    spi_init(W5500_SPI_PORT, 1000000); // 1MHz
    
    // Set SPI pins
    gpio_set_function(W5500_SCK_PIN, GPIO_FUNC_SPI);
    gpio_set_function(W5500_MOSI_PIN, GPIO_FUNC_SPI);
    gpio_set_function(W5500_MISO_PIN, GPIO_FUNC_SPI);
    
    // Set CS pin as output
    gpio_init(W5500_CS_PIN);
    gpio_set_dir(W5500_CS_PIN, GPIO_OUT);
    gpio_put(W5500_CS_PIN, 1); // CS high (inactive)
    
    // Set RST pin as output
    gpio_init(W5500_RST_PIN);
    gpio_set_dir(W5500_RST_PIN, GPIO_OUT);
    gpio_put(W5500_RST_PIN, 1); // RST high (active)
    
    // Set INT pin as input
    gpio_init(W5500_INT_PIN);
    gpio_set_dir(W5500_INT_PIN, GPIO_IN);
    gpio_pull_up(W5500_INT_PIN);
}

void wiznet_reset(void) {
    printf("Resetting WizNet W5500...\n");
    gpio_put(W5500_RST_PIN, 0);
    sleep_ms(100);  // Länger warten
    gpio_put(W5500_RST_PIN, 1);
    sleep_ms(500);  // Länger warten
    printf("WizNet reset complete\n");
}

void wiznet_cs_select(void) {
    gpio_put(W5500_CS_PIN, 0);
}

void wiznet_cs_deselect(void) {
    gpio_put(W5500_CS_PIN, 1);
}

uint8_t wiznet_read_reg(uint16_t addr) {
    wiznet_cs_select();
    
    // W5100S SPI frame: OpCode + Address(2) + Data
    uint8_t opcode = 0x0F;  // Read command
    uint8_t addr_h = (addr >> 8) & 0xFF;
    uint8_t addr_l = addr & 0xFF;
    
    spi_write_blocking(W5500_SPI_PORT, &opcode, 1);
    spi_write_blocking(W5500_SPI_PORT, &addr_h, 1);
    spi_write_blocking(W5500_SPI_PORT, &addr_l, 1);
    
    uint8_t data = 0;
    spi_read_blocking(W5500_SPI_PORT, 0, &data, 1);
    
    wiznet_cs_deselect();
    return data;
}

void wiznet_write_reg(uint16_t addr, uint8_t data) {
    wiznet_cs_select();
    
    // W5100S SPI frame: OpCode + Address(2) + Data
    uint8_t opcode = 0xF0;  // Write command
    uint8_t addr_h = (addr >> 8) & 0xFF;
    uint8_t addr_l = addr & 0xFF;
    
    spi_write_blocking(W5500_SPI_PORT, &opcode, 1);
    spi_write_blocking(W5500_SPI_PORT, &addr_h, 1);
    spi_write_blocking(W5500_SPI_PORT, &addr_l, 1);
    spi_write_blocking(W5500_SPI_PORT, &data, 1);
    
    wiznet_cs_deselect();
}