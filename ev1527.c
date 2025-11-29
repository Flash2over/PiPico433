#include "ev1527.h"
#include "cc1101.h"
#include "websocket_client.h"
#include "pico/stdlib.h"
#include <stdio.h>

#define EV1527_SYNC_HIGH 31  // ~10ms at 3.2kHz
#define EV1527_SYNC_LOW  10  // ~3ms
#define EV1527_BIT_HIGH  3   // ~1ms
#define EV1527_BIT_LOW_0 3   // ~1ms for bit 0
#define EV1527_BIT_LOW_1 9   // ~3ms for bit 1

static uint32_t bit_buffer = 0;
static uint8_t bit_count = 0;
static uint32_t last_time = 0;
static bool sync_found = false;

void ev1527_init(void) {
    bit_buffer = 0;
    bit_count = 0;
    sync_found = false;
    last_time = to_ms_since_boot(get_absolute_time());
}

void ev1527_process_bit(bool bit_value, uint32_t duration_us) {
    static uint32_t last_change = 0;
    static bool last_state = false;
    
    uint32_t now = time_us_32();
    
    if (last_change > 0) {
        uint32_t gap = now - last_change;
        
        // Look for sync (long low period > 6ms)
        if (!bit_value && last_state && gap > 6000) {
            if (!sync_found) {
                sync_found = true;
                bit_count = 0;
                bit_buffer = 0;
            }
        }
        
        // Decode data bits after sync
        if (sync_found && !bit_value && last_state) {
            // Falling edge - measure high pulse width (more tolerant)
            if (gap > 150 && gap < 700) {
                // Short pulse = bit 0
                bit_buffer = (bit_buffer << 1) | 0;
                bit_count++;
            } else if (gap > 700 && gap < 1600) {
                // Long pulse = bit 1
                bit_buffer = (bit_buffer << 1) | 1;
                bit_count++;
            }
            
            // Check for complete 24-bit code
            if (bit_count >= 24) {
                ev1527_decode_complete(bit_buffer);
                ev1527_reset();
            }
        }
    }
    
    last_change = now;
    last_state = bit_value;
    
    // Reset after long timeout
    static uint32_t last_activity = 0;
    if (bit_value != last_state) {
        last_activity = now;
    } else if (now - last_activity > 200000) { // 200ms timeout
        if (sync_found) {
            ev1527_reset();
        }
        last_activity = now;
    }
}

void ev1527_decode_complete(uint32_t code) {
    static uint32_t last_code = 0;
    static uint32_t last_time = 0;
    
    uint32_t now = to_ms_since_boot(get_absolute_time());
    
    // Skip duplicates within 200ms
    if (code == last_code && (now - last_time) < 200) {
        return;
    }
    
    last_code = code;
    last_time = now;
    
    uint32_t address = (code >> 4) & 0xFFFFF;
    uint8_t data = code & 0xF;
    
    char msg[128];
    snprintf(msg, sizeof(msg), 
             "{\"type\":\"ev1527\",\"address\":\"0x%05lX\",\"data\":\"0x%X\",\"raw\":\"0x%06lX\",\"source\":\"pico433\"}", 
             address, data, code);
    
    printf("EV1527 - Addr:0x%05lX Data:0x%X Raw:0x%06lX\n", address, data, code);
    ws_send(msg);
}

void ev1527_reset(void) {
    bit_buffer = 0;
    bit_count = 0;
    sync_found = false;
}