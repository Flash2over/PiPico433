#include <stdio.h>
#include "pico/stdlib.h"
#include "wiznet_init.h"
#include "wiznet_config.h"
#include "dhcp.h"
#include "websocket_client.h"
#include "cc1101.h"
#include "ev1527.h"
#include "network_debug.h"

int main()
{
    stdio_init_all();
    
    printf("=== PiPico433 Network Debug ===\n");
    
    // Initialize WizNet Ethernet HAT
    wiznet_spi_init();
    wiznet_reset();
    
    // Debug WizNet Status
    debug_wiznet_status();
    
    printf("WizNet Ethernet HAT initialized\n");
    
    // Initialize CC1101 and EV1527
    cc1101_init();
    ev1527_init();
    
    // Test CC1101 SPI communication first
    sleep_ms(100);
    cc1101_test_spi();
    sleep_ms(100);
    
    cc1101_set_rx_mode();
    printf("CC1101 433MHz receiver initialized\n");
    
    // Initial status check
    sleep_ms(100);
    cc1101_debug_status();
    
    // Initialize and request DHCP with debug
    dhcp_init();
    debug_dhcp_status();
    
    printf("Requesting DHCP...\n");
    
    if (dhcp_request()) {
        uint8_t ip[4];
        dhcp_get_ip(ip);
        char ip_msg[64];
        snprintf(ip_msg, sizeof(ip_msg), "DHCP successful! IP: %d.%d.%d.%d", ip[0], ip[1], ip[2], ip[3]);
        printf("%s\n", ip_msg);
        
        // Test network connectivity
        debug_network_connectivity();
        
        // Connect to WebSocket server
        if (ws_connect(SOCKETIO_SERVER, SOCKETIO_PORT, "/ws", "PiPico433")) {
            printf("WebSocket connection established\n");
        }
    } else {
        printf("DHCP failed\n");
        debug_network_connectivity();
    }

    uint32_t counter = 0;
    uint32_t last_bit_time = 0;
    bool last_bit_state = false;
    uint32_t last_reconnect = 0;
    
    while (true) {
        // Handle WebSocket communication (only try reconnect every 10 seconds)
        uint32_t now = to_ms_since_boot(get_absolute_time());
        if (!ws_is_connected() && (now - last_reconnect > 10000)) {
            printf("WebSocket disconnected, attempting reconnect...\n");
            if (ws_connect(SOCKETIO_SERVER, SOCKETIO_PORT, "/ws", "PiPico433")) {
                printf("Reconnected successfully\n");
            }
            last_reconnect = now;
        }
        
        // Check for CC1101 data and decode EV1527
        bool current_bit = cc1101_data_available();
        
        if (current_bit != last_bit_state) {
            ev1527_process_bit(current_bit, 0);
            last_bit_state = current_bit;
        }
        
        // Debug status every 30 seconds (no WebSocket spam)
        if (counter % 300000 == 0) {
            cc1101_debug_status();
        }
        

        
        counter++;
        sleep_us(100); // Fast loop for signal processing
    }
}
