#include "cc1101.h"
#include "wiznet_config.h"
#include "socketio.h"
#include "hardware/spi.h"
#include "hardware/gpio.h"
#include "pico/stdlib.h"
#include <stdio.h>

// CC1101 Register addresses
#define CC1101_IOCFG2    0x00
#define CC1101_IOCFG1    0x01
#define CC1101_IOCFG0    0x02
#define CC1101_FREQ2     0x0D
#define CC1101_FREQ1     0x0E
#define CC1101_FREQ0     0x0F
#define CC1101_MDMCFG4   0x10
#define CC1101_MDMCFG3   0x11
#define CC1101_MDMCFG2   0x12
#define CC1101_MDMCFG1   0x13
#define CC1101_MDMCFG0   0x14
#define CC1101_DEVIATN   0x15
#define CC1101_MCSM0     0x18
#define CC1101_FOCCFG    0x19
#define CC1101_FREND1    0x21
#define CC1101_FREND0    0x22
#define CC1101_FSCAL3    0x23
#define CC1101_FSCAL2    0x24
#define CC1101_FSCAL1    0x25
#define CC1101_FSCAL0    0x26
#define CC1101_FSTEST    0x29
#define CC1101_TEST2     0x2C
#define CC1101_TEST1     0x2D
#define CC1101_TEST0     0x2E

// Command strobes
#define CC1101_SRES      0x30
#define CC1101_SRX       0x34
#define CC1101_STX       0x35
#define CC1101_SIDLE     0x36

void cc1101_init(void) {
    // Initialize SPI1
    spi_init(CC1101_SPI_PORT, 1000000); // 1MHz
    
    // Set SPI pins
    gpio_set_function(CC1101_SCK_PIN, GPIO_FUNC_SPI);
    gpio_set_function(CC1101_MOSI_PIN, GPIO_FUNC_SPI);
    gpio_set_function(CC1101_MISO_PIN, GPIO_FUNC_SPI);
    
    // Set CS pin
    gpio_init(CC1101_CS_PIN);
    gpio_set_dir(CC1101_CS_PIN, GPIO_OUT);
    gpio_put(CC1101_CS_PIN, 1);
    
    // Set GDO pins
    gpio_init(CC1101_GDO0_PIN);
    gpio_set_dir(CC1101_GDO0_PIN, GPIO_IN);
    gpio_init(CC1101_GDO2_PIN);
    gpio_set_dir(CC1101_GDO2_PIN, GPIO_IN);
    
    sleep_ms(10);
    
    // Reset CC1101
    cc1101_reset();
    
    // Configure for 433MHz ASK/OOK
    cc1101_configure_433mhz();
}

void cc1101_reset(void) {
    gpio_put(CC1101_CS_PIN, 0);
    sleep_us(10);
    gpio_put(CC1101_CS_PIN, 1);
    sleep_us(40);
    gpio_put(CC1101_CS_PIN, 0);
    
    uint8_t cmd = CC1101_SRES;
    spi_write_blocking(CC1101_SPI_PORT, &cmd, 1);
    
    gpio_put(CC1101_CS_PIN, 1);
    sleep_ms(10);
}

void cc1101_write_reg(uint8_t reg, uint8_t value) {
    gpio_put(CC1101_CS_PIN, 0);
    
    uint8_t data[2] = {reg, value};
    spi_write_blocking(CC1101_SPI_PORT, data, 2);
    
    gpio_put(CC1101_CS_PIN, 1);
}

void cc1101_configure_433mhz(void) {
    // Working configuration for 433.92MHz ASK/OOK reception
    cc1101_write_reg(CC1101_IOCFG2, 0x0B);   // GDO2 - serial clock
    cc1101_write_reg(CC1101_IOCFG0, 0x0D);   // GDO0 - serial data output
    cc1101_write_reg(CC1101_FREQ2, 0x10);    // 433.92MHz
    cc1101_write_reg(CC1101_FREQ1, 0xB0);
    cc1101_write_reg(CC1101_FREQ0, 0x71);
    cc1101_write_reg(CC1101_MDMCFG4, 0x59);  // RX bandwidth ~325kHz
    cc1101_write_reg(CC1101_MDMCFG3, 0x93);  // Data rate ~4.8kBaud
    cc1101_write_reg(CC1101_MDMCFG2, 0x32);  // ASK/OOK, 30/32 sync word bits
    cc1101_write_reg(CC1101_MDMCFG1, 0x22);
    cc1101_write_reg(CC1101_MDMCFG0, 0xF8);
    cc1101_write_reg(CC1101_DEVIATN, 0x00);  // No deviation for ASK
    cc1101_write_reg(CC1101_MCSM0, 0x18);    // Auto calibrate
    cc1101_write_reg(CC1101_FOCCFG, 0x16);
    cc1101_write_reg(CC1101_FREND1, 0x56);   // Front end RX
    cc1101_write_reg(CC1101_FREND0, 0x10);
    cc1101_write_reg(CC1101_FSCAL3, 0xE9);
    cc1101_write_reg(CC1101_FSCAL2, 0x2A);
    cc1101_write_reg(CC1101_FSCAL1, 0x00);
    cc1101_write_reg(CC1101_FSCAL0, 0x1F);
    cc1101_write_reg(CC1101_FSTEST, 0x59);
    cc1101_write_reg(CC1101_TEST2, 0x81);
    cc1101_write_reg(CC1101_TEST1, 0x35);
    cc1101_write_reg(CC1101_TEST0, 0x09);
}

void cc1101_set_rx_mode(void) {
    gpio_put(CC1101_CS_PIN, 0);
    uint8_t cmd = CC1101_SRX;
    spi_write_blocking(CC1101_SPI_PORT, &cmd, 1);
    gpio_put(CC1101_CS_PIN, 1);
}

uint8_t cc1101_read_reg(uint8_t reg) {
    gpio_put(CC1101_CS_PIN, 0);
    
    uint8_t addr = reg | 0x80; // Read bit
    uint8_t result = 0;
    
    spi_write_blocking(CC1101_SPI_PORT, &addr, 1);
    spi_read_blocking(CC1101_SPI_PORT, 0, &result, 1);
    
    gpio_put(CC1101_CS_PIN, 1);
    return result;
}

void cc1101_test_spi(void) {
    // Test SPI communication by reading PARTNUM register
    uint8_t partnum = cc1101_read_reg(0xF0);
    uint8_t version = cc1101_read_reg(0xF1);
    
    char msg[64];
    snprintf(msg, sizeof(msg), "CC1101 PARTNUM:0x%02X VERSION:0x%02X", partnum, version);
    printf("%s\n", msg);
    socketio_log(msg);
    
    if (partnum == 0x00) {
        socketio_log("ERROR: CC1101 not responding - check SPI wiring");
    } else if (partnum == 0x80) {
        socketio_log("CC1101 detected successfully");
    } else {
        socketio_log("WARNING: Unexpected PARTNUM - possible wiring issue");
    }
}

void cc1101_debug_status(void) {
    uint8_t partnum = cc1101_read_reg(0xF0);
    uint8_t version = cc1101_read_reg(0xF1);
    uint8_t marcstate = cc1101_read_reg(0xF5);
    uint8_t rssi = cc1101_read_reg(0xF4);
    bool gdo0 = gpio_get(CC1101_GDO0_PIN);
    bool gdo2 = gpio_get(CC1101_GDO2_PIN);
    

    
    char msg[128];
    snprintf(msg, sizeof(msg), "CC1101 PN:0x%02X V:0x%02X State:0x%02X RSSI:0x%02X GDO0:%d GDO2:%d", 
             partnum, version, marcstate, rssi, gdo0, gdo2);
    printf("%s\n", msg);
    socketio_log(msg);
}

void cc1101_recalibrate(void) {
    // Force recalibration
    gpio_put(CC1101_CS_PIN, 0);
    uint8_t cmd = CC1101_SIDLE;
    spi_write_blocking(CC1101_SPI_PORT, &cmd, 1);
    gpio_put(CC1101_CS_PIN, 1);
    
    sleep_ms(10);
    
    // Back to RX
    cc1101_set_rx_mode();
    sleep_ms(10);
}

bool cc1101_data_available(void) {
    return gpio_get(CC1101_GDO0_PIN);
}