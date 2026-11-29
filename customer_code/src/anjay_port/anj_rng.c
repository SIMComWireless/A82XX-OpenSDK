/*
 * PRNG for CoAP tokens. DTLS is compiled out, so a cryptographic generator
 * is not required (see the porting guide, "non-secure deployments").
 */

#include <stddef.h>
#include <stdint.h>

#include <anj/compat/rng.h>

#include "sal_time.h"


int anj_rng_generate(uint8_t *buffer, size_t size)
{
    static uint32_t state;

    if (state == 0) {
        state = sal_systick(NULL) | 1u;
    }

    while (size > 0) {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        *buffer++ = (uint8_t) state;
        size--;
    }
    return 0;
}
