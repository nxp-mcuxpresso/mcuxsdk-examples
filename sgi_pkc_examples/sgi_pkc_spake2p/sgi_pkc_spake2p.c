/*
 * Copyright 2026 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "fsl_device_registers.h"
#include "fsl_debug_console.h"
#include "board.h"
#include "app.h"
#include "sgi_pkc_spake2p.h"

#include "mcux_sgi.h"
#include "mcux_pkc.h"
/*******************************************************************************
 * Definitions
 ******************************************************************************/

/*******************************************************************************
 * Prototypes
 ******************************************************************************/

/*******************************************************************************
 * Code
 ******************************************************************************/
/*!
 * @brief Main function
 */
int main(void)
{
    char ch;
    uint8_t pass = 0;
    uint8_t fail = 0;

    /* Init board hardware. */
    BOARD_InitHardware();

    /* Enable SGI and related HW (hash / MAC) */
    if (SGI_PowerDownWakeupInit(SGI0) != kStatus_Success)
    {
        PRINTF("\r\nSGI init failed\r\n");
    }

    /* Enable PKC and related HW (EC point arithmetic) */
    if (PKC_PowerDownWakeupInit(PKC0) != kStatus_Success)
    {
        PRINTF("\r\nPKC init failed\r\n");
    }

    PRINTF("\r\nSGI PKC SPAKE2+ example\r\n");
    PRINTF("\r\n============================\r\n");

    PRINTF("Matter (MATTER_PAKE) SPAKE2+ example:");
#if defined(MCUXCL_FEATURE_SPAKE2P_VARIANT_MATTER)
    if (mcuxClSpake2p_Matter_P256_example() == true)
    {
        pass++;
        PRINTF("pass \r\n");
    }
    else
    {
        fail++;
        PRINTF("fail \r\n");
    }
#else
    PRINTF("skipped \r\n");
#endif

    PRINTF("draft-02 SPAKE2+ key schedule example:");
#if defined(MCUXCL_FEATURE_SPAKE2P_VARIANT_MATTER)
    if (mcuxClSpake2p_Draft02_P256_example() == true)
    {
        pass++;
        PRINTF("pass \r\n");
    }
    else
    {
        fail++;
        PRINTF("fail \r\n");
    }
#else
    PRINTF("skipped \r\n");
#endif

    PRINTF("CCC Digital Key SPAKE2+ example:");
#if defined(MCUXCL_FEATURE_SPAKE2P_VARIANT_CCC)
    if (mcuxClSpake2p_CCC_P256_example() == true)
    {
        pass++;
        PRINTF("pass \r\n");
    }
    else
    {
        fail++;
        PRINTF("fail \r\n");
    }
#else
    PRINTF("skipped \r\n");
#endif

    PRINTF("RFC9383 SPAKE2+ example:");
#if defined(MCUXCL_FEATURE_SPAKE2P_VARIANT_RFC9383)
    if (mcuxClSpake2p_Rfc9383_P256_example() == true)
    {
        pass++;
        PRINTF("pass \r\n");
    }
    else
    {
        fail++;
        PRINTF("fail \r\n");
    }
#else
    PRINTF("skipped \r\n");
#endif

    PRINTF("KeySchedule helper unit test:");
#if defined(MCUXCL_FEATURE_SPAKE2P_VARIANT_RFC9383)
    if (mcuxClSpake2p_KeySchedule_test() == true)
    {
        pass++;
        PRINTF("pass \r\n");
    }
    else
    {
        fail++;
        PRINTF("fail \r\n");
    }
#else
    PRINTF("skipped \r\n");
#endif

    PRINTF("\r\n============================\r\n");
    PRINTF("RESULT: ");
    if (fail == 0)
    {
        PRINTF("All %d test PASS!!\r\n", pass);
    }
    else
    {
        PRINTF("%d / %d test PASSED, %d FAILED!!\r\n", pass, pass + fail, fail);
    }

    PRINTF("SGI PKC example END \r\n");
    while (1)
    {
        ch = GETCHAR();
        PUTCHAR(ch);
    }
}
