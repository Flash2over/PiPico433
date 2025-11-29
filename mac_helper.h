#ifndef MAC_HELPER_H
#define MAC_HELPER_H

#include <stdint.h>

void generate_mac_from_pico_id(uint8_t mac[6]);
void print_mac_address(uint8_t mac[6]);
void print_pico_unique_id(void);

#endif