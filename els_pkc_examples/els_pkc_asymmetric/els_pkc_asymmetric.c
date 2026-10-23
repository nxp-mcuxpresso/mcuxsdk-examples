/*
 * Copyright 2020-2021,2024,2026 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "fsl_device_registers.h"
#include "fsl_debug_console.h"
#include "board.h"
#include "app.h"
#include <mcuxClConfig.h> /* Exported CLib feature flags (MCUXCL_FEATURE_*) */
#include "mcuxCsslExamples.h"
#include "els_pkc_asymmetric.h"
#include "mcux_els.h"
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

    /* Enable ELS and related clocks */
    if (ELS_PowerDownWakeupInit(ELS) != kStatus_Success)
    {
        PRINTF("\r\nELS init failed\r\n");
        return kStatus_Fail;
    }

    PRINTF("\r\nELS PKC asymmetric cipher example\r\n");
    PRINTF("\r\n============================\r\n");

    PRINTF("ELS ECC P-256 keygen sign verify:");
    if (mcuxClEls_Ecc_Keygen_Sign_Verify_example() == ELS_PKC_EXAMPLE_STATUS_OK)
    {
        pass++;
        PRINTF("pass \r\n");
    }
    else
    {
        fail++;
        PRINTF("fail \r\n");
    }

#if defined(MCUXCL_FEATURE_ECC_ECDSA_DETERMINISTIC)
    PRINTF("PKC ECDSA P-384 sign:");
    if (mcuxClEcc_ECDSA_Deterministic_NIST_P384_example() == ELS_PKC_EXAMPLE_STATUS_OK)
    {
        pass++;
        PRINTF("pass \r\n");
    }
    else
    {
        fail++;
        PRINTF("fail \r\n");
    }
#endif /* MCUXCL_FEATURE_ECC_ECDSA_DETERMINISTIC */

    PRINTF("PKC RSA no-verify:");
    if (mcuxClRsa_verify_NoVerify_example() == ELS_PKC_EXAMPLE_STATUS_OK)
    {
        pass++;
        PRINTF("pass \r\n");
    }
    else
    {
        fail++;
        PRINTF("fail \r\n");
    }

    PRINTF("PKC RSA sign no-encode:");
    if (mcuxClRsa_sign_NoEncode_example() == ELS_PKC_EXAMPLE_STATUS_OK)
    {
        pass++;
        PRINTF("pass \r\n");
    }
    else
    {
        fail++;
        PRINTF("fail \r\n");
    }

    PRINTF("PKC RSA-PSS sign SHA256:");
    if (mcuxClRsa_sign_pss_sha2_256_example() == ELS_PKC_EXAMPLE_STATUS_OK)
    {
        pass++;
        PRINTF("pass \r\n");
    }
    else
    {
        fail++;
        PRINTF("fail \r\n");
    }

    PRINTF("PKC RSA-PSS verify SHA256:");
    if (mcuxClRsa_verify_pssverify_sha2_256_example() == ELS_PKC_EXAMPLE_STATUS_OK)
    {
        pass++;
        PRINTF("pass \r\n");
    }
    else
    {
        fail++;
        PRINTF("fail \r\n");
    }

    PRINTF("PKC ECC Curve25519:");
    if (mcuxClEcc_MontDH_Curve25519_example() == ELS_PKC_EXAMPLE_STATUS_OK)
    {
        pass++;
        PRINTF("pass \r\n");
    }
    else
    {
        fail++;
        PRINTF("fail \r\n");
    }

    PRINTF("TLS Master session keys:");
    if (mcuxClEls_Tls_Master_Key_Session_Keys_example() == ELS_PKC_EXAMPLE_STATUS_OK)
    {
        pass++;
        PRINTF("pass \r\n");
    }
    else
    {
        fail++;
        PRINTF("fail \r\n");
    }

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

    PRINTF("ELS example END \r\n");
    while (1)
    {
        ch = GETCHAR();
        PUTCHAR(ch);
    }
}
