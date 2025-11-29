#ifndef CC1101_H
#define CC1101_H

#include <stdint.h>
#include <stdbool.h>

void cc1101_init(void);
void cc1101_reset(void);
void cc1101_write_reg(uint8_t reg, uint8_t value);
uint8_t cc1101_read_reg(uint8_t reg);
void cc1101_configure_433mhz(void);
void cc1101_set_rx_mode(void);
bool cc1101_data_available(void);
void cc1101_debug_status(void);
void cc1101_test_spi(void);
void cc1101_recalibrate(void);

#endif