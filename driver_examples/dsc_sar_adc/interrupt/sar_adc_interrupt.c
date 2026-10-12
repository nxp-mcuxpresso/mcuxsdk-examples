/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "fsl_debug_console.h"
#include "board.h"
#include "app.h"
#include "fsl_sar_adc.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/
/* ADC peripheral and interrupt configuration - defined in board-specific app.h:
 *   DEMO_SARADC_BASE               : SARADC peripheral base pointer (e.g. ADC)
 *   DEMO_SARADC_IRQn               : SARADC IRQ number
 *   DEMO_SARADC_IRQ_HANDLER_FUNC   : SARADC IRQ handler function name
 *   DEMO_SARADC_USER_CHANNEL       : A-side analog channel to convert (0~31)
 */

/* 12-bit standard resolution, JLEFT=0: result is at bit[14:3]; right-shift by 3. */
#define DEMO_SARADC_RESULT_SHIFT (3U)
#define DEMO_SARADC_FULL_RANGE   (4096U)

#define LOG_INFO (void)PRINTF

/*******************************************************************************
 * Prototypes
 ******************************************************************************/
void DEMO_SARADC_IRQ_HANDLER_FUNC(void);

/*******************************************************************************
 * Variables
 ******************************************************************************/
volatile bool g_SarAdcConversionCompletedFlag = false;
saradc_conversion_result_t g_SarAdcResult;

/*******************************************************************************
 * Code
 ******************************************************************************/
#pragma interrupt alignsp saveall
void DEMO_SARADC_IRQ_HANDLER_FUNC(void)
{
    uint32_t status;

    status = SARADC_GetScanSequenceStatusFlags(DEMO_SARADC_BASE);

    if (0U != (status & kSARADC_EndofScanAFlag))
    {
        /* Clear End-of-Scan flag for ADCA. */
        SARADC_ClearScanSequenceStatusFlags(DEMO_SARADC_BASE, kSARADC_EndofScanAFlag);

        /* Read CMD1 result; reading also clears the result-ready flag. */
        SARADC_GetConversionResult(DEMO_SARADC_BASE, 1U, &g_SarAdcResult);

        g_SarAdcConversionCompletedFlag = true;
    }

    SDK_ISR_EXIT_BARRIER;
}
#pragma interrupt off

/*!
 * @brief Main function
 */
int main(void)
{
    saradc_config_t sAdcConfig;

    BOARD_InitHardware();

    LOG_INFO("MCUX SDK version: %s\r\n", MCUXSDK_VERSION_FULL_STR);
    LOG_INFO("SARADC Interrupt Example\r\n");

    /*
     * Populate the whole SARADC configuration then bring the module up with a single
     * SARADC_Init call: the conversion command sequence, the End-of-Scan interrupt and
     * the final ADC enable are all applied from this structure.
     */
    SARADC_GetDefaultConfig(&sAdcConfig);

    sAdcConfig.bEnableAnalogPreEnable = true; /* Pre-enable analog for minimum trigger latency. */

    /* CMD1: single-ended A-side, standard 12-bit resolution, longest sample time. */
    sAdcConfig.sConvCmdConfig[0].u32ChannelNumber  = DEMO_SARADC_USER_CHANNEL;
    sAdcConfig.sConvCmdConfig[0].u32ResolutionMode = kSARADC_ResolutionStandard;
    sAdcConfig.sConvCmdConfig[0].u32SampleTimeMode = kSARADC_SampleTime131_5;

    /* Mark CMD2 as the sequence terminator so the scan ends after CMD1. */
    sAdcConfig.sConvCmdConfig[1].u32DisableCommand = true;

    /* Enable the End-of-Scan interrupt for ADCA. */
    sAdcConfig.u32InterruptMask = (uint32_t)kSARADC_InterruptEndOfScanA;

    SARADC_Init(DEMO_SARADC_BASE, &sAdcConfig);

    /* Run full calibration: offset, optional high-speed, and gain. The ADC is already
     * enabled by SARADC_Init (config.bEnableAdc defaults to true). */
    if (kStatus_Success != SARADC_DoCalibration(DEMO_SARADC_BASE))
    {
        LOG_INFO("Calibration failed.\r\n");
        return 0;
    }

    (void)EnableIRQWithPriority(DEMO_SARADC_IRQn, DEMO_SARADC_IRQ_PRIO);

    LOG_INFO("ADC Full Range: %d\r\n", DEMO_SARADC_FULL_RANGE);
    LOG_INFO("Please press any key to get user channel's ADC value.\r\n");

    while (1)
    {
        GETCHAR();

        /* Issue a software trigger to start conversion (Trigger0 starts ADCA). */
        SARADC_SetSoftwareTrigger(DEMO_SARADC_BASE, kSARADC_SoftwareTrigger0);

        /* Wait for End-of-Scan interrupt to signal conversion complete. */
        while (!g_SarAdcConversionCompletedFlag)
        {
        }

        /* u16ResultLow holds bit[14:3] of the 12-bit value; right-shift by 3 to recover. */
        LOG_INFO("ADC value: %d\r\n", (g_SarAdcResult.u16ResultLow >> DEMO_SARADC_RESULT_SHIFT));

        g_SarAdcConversionCompletedFlag = false;
    }
}
