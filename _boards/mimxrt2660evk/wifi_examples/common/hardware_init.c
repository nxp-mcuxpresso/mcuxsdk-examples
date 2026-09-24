/*
 * Copyright 2026 NXP
 * All rights reserved.
 *
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/*${header:start}*/
#include "pin_mux.h"
#include "clock_config.h"
#include "board.h"
#include "fsl_common.h"
#include "ele_crypto.h"
/*${header:end}*/

/*${function:start}*/
void BOARD_InitHardware(void)
{
    /* Board common setting: MPU, Power and Clock Tree, TRDC, and Debug Console init. */
    BOARD_CommonSetting();
    BOARD_InitUSDHC0Pins();
    BOARD_InitUSDHC1Pins();
    /* MIMXRT2660-EVK ships two LPI2C0 IO expanders driving SDHC pins: U23 PCAL6524
     * for SD_PWREN and a second PCA9555 for card-detect / EXP_nIRQ2. Both pad-mux
     * helpers live in pin_mux.c; their I2C SDA/SCL muxes overlap (idempotent),
     * and each adds its own INT pin (PIO2_27 for PCAL6524, PIO3_29 for PCA9555). */
    BOARD_Init6524Pins();
    BOARD_InitPCA9555Pins();
}
/*${function:end}*/

/*
 * RT2660 uses ELE S100 which is not yet covered by the generic
 * component.psa_crypto_driver.ele_s4xx.  Provide a board-local
 * mbedtls_platform_get_entropy() that calls the ELE RNG API directly,
 * following the same pattern as psa_crypto_examples and edgefast_open
 * examples on this board.
 *
 * Note: mbedtls_hardware_poll() (legacy 3.x entropy) lives in hardware_poll.c.
 */
#include "mbedtls/build_info.h"
#if defined(MBEDTLS_VERSION_NUMBER) && (MBEDTLS_VERSION_NUMBER >= 0x04000000)
#include <stddef.h>
#include "psa/crypto_driver_random.h"

int mbedtls_platform_get_entropy(psa_driver_get_entropy_flags_t flags,
                                 size_t *estimate_bits,
                                 unsigned char *output, size_t output_size)
{
    status_t result;
    uint32_t trng_state = 0u;

    (void) flags;

    if (output == NULL || estimate_bits == NULL || output_size == 0) {
        return -0x003C; /* MBEDTLS_ERR_ENTROPY_SOURCE_FAILED */
    }

    (void) ELE_GetTrngState(MAIN__SENTMU0_SENTMUA, &trng_state);
    if ((trng_state & 0xFF00u) != ((uint32_t)kELE_TRNG_CSAL_success << 8u)) {
        (void) ELE_StartRng(MAIN__SENTMU0_SENTMUA);
    }
    do {
        result = ELE_GetTrngState(MAIN__SENTMU0_SENTMUA, &trng_state);
    } while (!(((trng_state & 0xFFu) == (uint32_t)kELE_TRNG_ready) &&
               ((trng_state & 0xFF00u) == ((uint32_t)kELE_TRNG_CSAL_success << 8u))));

    result = ELE_RngGetRandom(MAIN__SENTMU0_SENTMUA, (uint32_t *)output, output_size, kNoReseed);
    if (result != kStatus_Success) {
        return -0x003C;
    }

    *estimate_bits = output_size * 8u;
    return 0;
}
#endif
