/*
 * Monotonic time from sal_systick (milliseconds since boot) and wall time
 * from sal_gettimeofday. Replaces src/anj/compat/posix/anj_time.c.
 */

#include <stdint.h>

#include <anj/compat/time.h>
#include <anj/time.h>

#include "sal_time.h"


anj_time_monotonic_t anj_time_monotonic_now(void)
{
    /* sal_systick wraps at 2^32 ms. Fold that into a 64-bit millisecond count
     * so registration lifetime math does not jump backwards. */
    static unsigned int last_ms;
    static uint64_t hi_ms;
    unsigned int ms = sal_systick(NULL);

    if (ms < last_ms) {
        hi_ms += (1ULL << 32);
    }
    last_ms = ms;

    return anj_time_monotonic_new((int64_t) ((hi_ms + ms) * 1000ULL),
                                  ANJ_TIME_UNIT_US);
}

anj_time_real_t anj_time_real_now(void)
{
    struct sal_timeval tv;

    /* NoSec does not check certificates. A clock that is still at the epoch
     * is acceptable; Send timestamps are not used by the demo. */
    if (sal_gettimeofday(&tv, NULL) != 0) {
        return anj_time_real_new(0, ANJ_TIME_UNIT_S);
    }

    return anj_time_real_new((int64_t) tv.tv_sec * 1000000LL
                                     + (int64_t) tv.tv_usec,
                             ANJ_TIME_UNIT_US);
}
