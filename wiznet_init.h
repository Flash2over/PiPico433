#ifndef WIZNET_INIT_H
#define WIZNET_INIT_H

#include <stdint.h>

void wiznet_spi_init(void);
void wiznet_reset(void);
void wiznet_cs_select(void);
void wiznet_cs_deselect(void);
uint8_t wiznet_read_reg(uint16_t addr);
void wiznet_write_reg(uint16_t addr, uint8_t data);

#endif