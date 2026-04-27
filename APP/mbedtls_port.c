/********************************** (C) COPYRIGHT *******************************
 * MbedTLS port glue for CH58x baremetal firmware.
 * Only provides the minimal hooks required by our handshake flow.
 *******************************************************************************/
#include "CH58x_common.h"

/* mbedTLS uses this when MBEDTLS_ENTROPY_HARDWARE_ALT is enabled. */
#include "mbedtls/entropy.h"

int mbedtls_hardware_poll(void *data, unsigned char *output, size_t len, size_t *olen)
{
    (void)data;

    /* Best-effort entropy: mix timers + system clock.
     * For production, replace with a true TRNG source if available.
     */
    uint32_t x = (uint32_t)R16_TMR3_COUNT ^ ((uint32_t)R32_RTC_CNT_32K >> 8);
    size_t i;
    for(i = 0; i < len; i++)
    {
        x = x * 1664525u + 1013904223u;
        output[i] = (unsigned char)(x >> 24);
    }
    *olen = len;
    return 0;
}

