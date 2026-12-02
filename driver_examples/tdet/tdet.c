/*
 * Copyright 2023, 2025-2026 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*******************************************************************************
 * Includes
 ******************************************************************************/

#include "fsl_device_registers.h"
#include "fsl_debug_console.h"
#include "board.h"
#include "app.h"

#include "fsl_tdet.h"

#include <string.h>

/*******************************************************************************
 * Definitions
 ******************************************************************************/
#define EXAMPLE_TDET_INSTANCE      (0U)
/* Maximum time to wait for the active tamper detection, and the polling step. */
#define EXAMPLE_ACTIVE_TAMPER_TIMEOUT_MS (2000U)
#define EXAMPLE_ACTIVE_TAMPER_POLL_MS    (10U)
/*******************************************************************************
 * Variables
 ******************************************************************************/

/*******************************************************************************
 * Prototypes
 ******************************************************************************/

/*******************************************************************************
 * Code
 ******************************************************************************/

/* Redefined IRQ handler defined by user APP */
void TDET_DriverIRQHandler(void)
{
    NVIC_DisableIRQ(TAMPER_INTERRUPT);

    PRINTF("TDET IRQ Reached!\r\n");

    PRINTF("Clear TDET IRQ r\n");
    
    DIGTMP_Type *tdetBases[] = DIGTMP_BASE_PTRS;
    DIGTMP_Type *base = tdetBases[EXAMPLE_TDET_INSTANCE];

    (void)TDET_ClearStatusFlags(base, (uint32_t)kTDET_StatusAll);

    NVIC_EnableIRQ(TAMPER_INTERRUPT);

    SDK_ISR_EXIT_BARRIER;
}

/*!
 * @brief Main function.
 */
int main(void)
{
    status_t result = kStatus_Fail;

    uint32_t flags;

    tdet_config_t myConfig;

    DIGTMP_Type *tdetBases[] = DIGTMP_BASE_PTRS;
    DIGTMP_Type *base = tdetBases[EXAMPLE_TDET_INSTANCE];

    /* Init hardware */
    BOARD_InitHardware();

    PRINTF("MCUX SDK version: %s\r\n", MCUXSDK_VERSION_FULL_STR);

    PRINTF("TDET Peripheral Driver Example\r\n\r\n");

    result = TDET_Init(base);
    if (result != kStatus_Success)
    {
        PRINTF("Error while TDET Init.\r\n");
        return 1;
    }

    flags = 0;

    TDET_SoftwareReset(base);

    result = TDET_GetStatusFlags(base, &flags);
    if ((result == kStatus_Success) && (kTDET_StatusTamperFlag & flags))
    {
        result = TDET_ClearStatusFlags(base, kTDET_StatusAll);
    }

    TDET_GetDefaultConfig(base, &myConfig);

    result = TDET_SetConfig(base, &myConfig);

    NVIC_EnableIRQ(TAMPER_INTERRUPT);

    // TDET_EnableInterrupts(base, kTDET_InterruptAll);

    /* force Tamper Detect Flag to be set. */
    result = TDET_ForceTamper(base);

    flags  = 0;
    result = TDET_GetStatusFlags(base, &flags);
    if ((result == kStatus_Success) && (kTDET_StatusTamperFlag & flags))

    {
        PRINTF("Tampering detected Tamper Detect Flag is set \r\n\r\n");
    }

    result = TDET_ClearStatusFlags(base, kTDET_StatusAll);

    PRINTF("Passive tamper example \r\n");
   /* Set external tamper TAMPER_PASSIVE_EXTPIN */

    tdet_pin_config_t tamper_cfg;

    TDET_PinGetDefaultConfig(base, &tamper_cfg);

    /* Set value as inverted so it should be triggered even without need to connecting anything */
    tamper_cfg.pinPolarity = kTDET_TamperPinPolarityExpectInverted; /*Configure tamper pin to be inverted*/

    result = TDET_PinSetConfig(base, &tamper_cfg, TAMPER_PASSIVE_EXTPIN);

    result = TDET_EnableTampers(base, TAMPER_PASSIVE);
    // result = TDET_EnableInterrupts(base, kTDET_InterruptTamperPinTamper0);

    /* Check if bit in Status register has been set for Tamper Pin flag*/

    flags  = 0;
    result = TDET_GetStatusFlags(base, &flags);
    if ((result == kStatus_Success) && (TAMPER_PASSIVE_STATUS & flags))
    {
        PRINTF("Tampering detected on Passive TAMPER \r\n\r\n");
    }
    else
    {
        PRINTF("No tampering detected on Passive TAMPER \r\n\r\n");
    }
    result = TDET_DisableTampers(base, TAMPER_PASSIVE);

    result = TDET_ClearStatusFlags(base, TAMPER_PASSIVE_STATUS);

#if (FSL_FEATURE_TDET_HAS_ACTIVE_TAMPER) && defined(TAMPER_TX_EXTPIN) && defined(TAMPER_RX_EXTPIN)
    
    PRINTF("Active tamper example \r\n");

    tdet_pin_config_t active_tamper_cfg_tx;
    tdet_pin_config_t active_tamper_cfg_rx;

    tdet_active_tamper_config_t active_tamper_seting;

    active_tamper_seting.activeTamperPolynomial = 111u;
    active_tamper_seting.activeTamperShift      = 2u;

    result = TDET_ActiveTamperSetConfig(base, &active_tamper_seting, kTDET_ActiveTamperRegister0);

    TDET_PinGetDefaultConfig(base, &active_tamper_cfg_tx);

    active_tamper_cfg_tx.pinDirection =
        kTDET_TamperPinDirectionOut; /*Set tamper pin to be output driving inverse of expected value*/

    active_tamper_cfg_tx.pinPolarity = kTDET_TamperPinPolarityExpectInverted; /*Configure tamper pin to be inverted*/
    active_tamper_cfg_tx.tamperPinExpected =
        kTDET_GlitchFilterExpectedActTamperOut0; /*Specify expected value for tamper pin as active tamper 0 output */

    result = TDET_PinSetConfig(base, &active_tamper_cfg_tx, TAMPER_TX_EXTPIN);

    TDET_PinGetDefaultConfig(base, &active_tamper_cfg_rx);

    active_tamper_cfg_rx.tamperPinExpected =
        kTDET_GlitchFilterExpectedActTamperOut0;  /*Specify expected value for tamper pin as active tamper 0 output */
    active_tamper_cfg_rx.tamperPullEnable = true; /*Enable pull-resistor on tamper pin*/
    active_tamper_cfg_rx.glitchFilterWidth =
        10; /*Specify glitch filter width of 22 [(10+1)*2] clock edges on tamper pin*/
    active_tamper_cfg_rx.glitchFilterEnable = true; /*Enable glitch filter on tamper pin*/

    result = TDET_PinSetConfig(base, &active_tamper_cfg_rx, TAMPER_RX_EXTPIN);

    result = TDET_EnableTampers(base, TAMPER_RX);

    /*
     * The active tamper is clocked from the slow VBAT clock and the RX pin uses the glitch filter,
     * so the mismatch takes some time to be detected. Poll the RX status flag until it is set or
     * the timeout expires, instead of reading it once right after enabling.
     */
    for (uint32_t waitMs = 0U; waitMs < EXAMPLE_ACTIVE_TAMPER_TIMEOUT_MS; waitMs += EXAMPLE_ACTIVE_TAMPER_POLL_MS)
    {
        flags  = 0;
        result = TDET_GetStatusFlags(base, &flags);
        if ((result == kStatus_Success) && (TAMPER_RX_STATUS & flags))
        {
            break;
        }
        SDK_DelayAtLeastUs(EXAMPLE_ACTIVE_TAMPER_POLL_MS * 1000U, SystemCoreClock);
    }

    /* Check for tamper detection */

    flags  = 0;
    result = TDET_GetStatusFlags(base, &flags);

    if ((result == kStatus_Success) && (TAMPER_RX_STATUS & flags))
    {
        PRINTF("Tampering detected on active tamper \r\n\r\n");
    }
    else
    {
        PRINTF("No tampering detected on active tamper \r\n\r\n");
    }
    
#endif /* (FSL_FEATURE_TDET_HAS_ACTIVE_TAMPER) && defined(TAMPER_TX_EXTPIN) && defined(TAMPER_RX_EXTPIN) */

    /* Deinit TDET */
    TDET_Deinit(base);

    PRINTF("End of example\r\n");
    /* End of example */
    while (1)
    {
    }
}