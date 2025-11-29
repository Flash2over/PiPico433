#include "mac_helper.h"
#include "wiznet_config.h"
#include "pico/stdlib.h"
#include "pico/unique_id.h"
#include <stdio.h>

void generate_mac_from_pico_id(uint8_t mac[6]) {
    pico_unique_board_id_t board_id;
    pico_get_unique_board_id(&board_id);
    
    // Generate MAC from Pico unique ID
    mac[0] = 0x02; // Locally administered
    mac[1] = 0x00;
    mac[2] = board_id.id[0];
    mac[3] = board_id.id[1]; 
    mac[4] = board_id.id[2];
    mac[5] = board_id.id[3];
}

void print_mac_address(uint8_t mac[6]) {
    printf("MAC Address: %02X:%02X:%02X:%02X:%02X:%02X\n",
           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

void print_pico_unique_id(void) {
    pico_unique_board_id_t board_id;
    pico_get_unique_board_id(&board_id);
    
    printf("Pico Unique ID: ");
    for (int i = 0; i < PICO_UNIQUE_BOARD_ID_SIZE_BYTES; i++) {
        printf("%02X", board_id.id[i]);
    }
    printf("\n");
}