/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*
 * Software-only mbedTLS entropy stub for the mimxrt2660evk lwIP TLS examples.
 *
 * These examples build mbedTLS fully in software: the ELE S1xx/S4xx PSA driver
 * is disabled in prj.conf, and RT2660 has no in-tree TRNG/RNG driver, so nothing
 * provides mbedtls_hardware_poll(). This stub returns a deterministic
 * LCG-derived stream so that psa_crypto_init() can seed its DRBG.
 *
 * WARNING: the output is NOT random. The same stream is produced on every boot,
 * so TLS keys and nonces are predictable. For demonstration only; replace with
 * a real entropy source before relying on the security of the connection.
 */

#include <stddef.h>
#include <stdint.h>

int mbedtls_hardware_poll(void *data, unsigned char *output, size_t len, size_t *olen);

int mbedtls_hardware_poll(void *data, unsigned char *output, size_t len, size_t *olen)
{
    static uint32_t s_state = 0xDEADBEEFU;
    size_t i;

    (void)data;

    for (i = 0U; i < len; i++)
    {
        /* Numerical Recipes LCG; deterministic on purpose, see file header. */
        s_state   = (s_state * 1664525U) + 1013904223U;
        output[i] = (unsigned char)(s_state >> 24);
    }

    if (olen != NULL)
    {
        *olen = len;
    }
    return 0;
}
