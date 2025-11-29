#ifndef EV1527_H
#define EV1527_H

#include <stdint.h>
#include <stdbool.h>

void ev1527_init(void);
void ev1527_process_bit(bool bit_value, uint32_t duration_us);
void ev1527_decode_complete(uint32_t code);
void ev1527_reset(void);

#endif