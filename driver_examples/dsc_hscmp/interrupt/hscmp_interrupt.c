/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "fsl_debug_console.h"
#include "board.h"
#include "app.h"
#include "fsl_hscmp.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/

/*******************************************************************************
 * Prototypes
 ******************************************************************************/
void DEMO_HSCMP_IRQ_HANDLER_FUNC(void);

/*******************************************************************************
 * Variables
 ******************************************************************************/

/*******************************************************************************
 * Code
 ******************************************************************************/
#pragma interrupt alignsp saveall
void DEMO_HSCMP_IRQ_HANDLER_FUNC(void)
{
    HSCMP_ClearStatusFlags(DEMO_HSCMP_BASE, kHSCMP_OutputRisingEventFlag | kHSCMP_OutputFallingEventFlag);

    if (kHSCMP_OutputAssertEventFlag == (kHSCMP_OutputAssertEventFlag & HSCMP_GetStatusFlags(DEMO_HSCMP_BASE)))
    {
        LED_ON(); /* Turn on the led. */
    }
    else
    {
        LED_OFF(); /* Turn off the led. */
    }

    SDK_ISR_EXIT_BARRIER;
}
#pragma interrupt off

/*!
 * @brief Main function
 */
int main(void)
{
    hscmp_config_t sHscmpConfig;

    /* Initialize hardware. */
    BOARD_InitHardware();

    PRINTF("MCUX SDK version: %s\r\n", MCUXSDK_VERSION_FULL_STR);
    PRINTF("HSCMP Interrupt Example.\r\n");

    /*
     * Populate the whole HSCMP configuration then bring the module up with a single
     * HSCMP_Init call: the comparator options, the internal DAC, the input channels
     * and the rising/falling interrupts are all applied from this structure. The
     * comparator itself is left disabled here and enabled explicitly at the end.
     *
     *   sHscmpConfig.bEnableComparator    = true;
     *   sHscmpConfig.bEnableStopMode      = false;
     *   sHscmpConfig.bEnableOutputPin     = false;
     *   sHscmpConfig.bUseUnfilteredOutput = false;
     *   sHscmpConfig.bEnableInvertOutput  = false;
     *   sHscmpConfig.eHysteresisMode      = kHSCMP_HysteresisLevel0;
     *   sHscmpConfig.eFuncClockSel        = kHSCMP_FuncClockSource0;
     */
    HSCMP_GetDefaultConfig(&sHscmpConfig);

    sHscmpConfig.bEnableComparator = false;
    sHscmpConfig.eFuncClockSel     = DEMO_HSCMP_FUNC_CLK_SEL;

    /* Configure the internal DAC to output half of the reference voltage. */
    sHscmpConfig.sDacConfig.bEnableDac = true;
    sHscmpConfig.sDacConfig.u8DacValue =
        ((HSCMP_DCR_DAC_DATA_MASK >> HSCMP_DCR_DAC_DATA_SHIFT) >> 1U); /* Half of reference voltage. */

    /* Select the HSCMP input channels for the plus and minus ports. */
    sHscmpConfig.u32PositiveChannel = DEMO_HSCMP_USER_CHANNEL;
    sHscmpConfig.u32NegativeChannel = DEMO_HSCMP_DAC_CHANNEL;

    /* Enable the rising and falling output event interrupts. */
    sHscmpConfig.u32InterruptMask =
        (uint32_t)kHSCMP_OutputRisingInterruptEnable | (uint32_t)kHSCMP_OutputFallingInterruptEnable;

    HSCMP_Init(DEMO_HSCMP_BASE, &sHscmpConfig);

    /* Init the LED. */
    LED_INIT();

    /* Enable the HSCMP interrupt in the interrupt controller. */
    (void)EnableIRQWithPriority(DEMO_HSCMP_IRQn, DEMO_HSCMP_IRQ_PRIO);

    /* Enable HSCMP after all configuration is done. */
    HSCMP_Enable(DEMO_HSCMP_BASE);

    while (1)
    {
    }
}
