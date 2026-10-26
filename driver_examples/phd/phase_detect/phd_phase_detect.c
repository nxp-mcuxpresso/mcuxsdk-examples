/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "fsl_debug_console.h"
#include "board.h"
#include "app.h"
#include "fsl_phd.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/
#define LOG_INFO (void)PRINTF

/*******************************************************************************
 * Prototypes
 ******************************************************************************/

/*******************************************************************************
 * Variables
 ******************************************************************************/

/*******************************************************************************
 * Code
 ******************************************************************************/
/*!
 * @brief ISR for PHD comparator 0 interrupt.
 */
void DEMO_PHD_IRQ_HANDLER(void)
{
    /* Use COUT to determine the current comparator output level. */
    if (0U != (PHD_GetComparator0StatusFlags(DEMO_PHD_BASE) & (uint32_t)kPHD_ComparatorRisingFlag))
    {
        PHD_ClearComparator0StatusFlags(DEMO_PHD_BASE, (uint32_t)kPHD_ComparatorRisingFlag);
        LED_RED_ON(); /* INP > virtual neutral: rising zero-crossing detected. */
    }

    if (0U != (PHD_GetComparator0StatusFlags(DEMO_PHD_BASE) & (uint32_t)kPHD_ComparatorFallingFlag))
    {
        PHD_ClearComparator0StatusFlags(DEMO_PHD_BASE, (uint32_t)kPHD_ComparatorFallingFlag);
        LED_RED_OFF(); /* INP < virtual neutral: falling zero-crossing detected. */
    }

    SDK_ISR_EXIT_BARRIER;
}

/*!
 * @brief Main function
 */
int main(void)
{
    phd_config_t phdConfig;
    phd_comparator_config_t phdcmpConfig;

    /* Initialize hardware. */
    BOARD_InitHardware();

    LOG_INFO("MCUX SDK version: %s\r\n", MCUXSDK_VERSION_FULL_STR);

    LOG_INFO("PHD Phase Detect Example.\r\n");
    LOG_INFO("The example compare PHD external input with virtual neutral.\r\n");
    LOG_INFO("LED turns on when the input rises above virtual neutral voltage, ");
    LOG_INFO("and turns off when it falls below.\r\n");

    /* Initialize PHD module. */
    /*
     * phdConfig.enableComparatorInStopMode = false;
     * phdConfig.hysteresisLevel            = kPHD_HysteresisLevel0;
     * phdConfig.clockSource                = kPHD_FuncClockSource0;
     * phdConfig.enableExternalNeutral      = false;
     * phdConfig.enableInternalNeutral      = false;
     * phdConfig.enableVirtualNetwork       = false;
     * phdConfig.ibiasTrim                  = kPHD_IbiasTrimValue0;
     * phdConfig.filterCount                = kPHD_FilterCountBypass;
     * phdConfig.filterPeriod               = 0U;
     */
    PHD_GetDefaultConfig(&phdConfig);

    /* Enable virtual resistor network. */
    phdConfig.enableVirtualNetwork  = true;
    phdConfig.enableInternalNeutral = false;
    phdConfig.enableExternalNeutral = false;
    phdConfig.clockSource = DEMO_PHD_FUNC_CLK_SEL;
    phdConfig.filterPeriod = 100U;
    phdConfig.filterCount = kPHD_FilterCount4;
    (void)PHD_Init(DEMO_PHD_BASE, &phdConfig);

    /* Configure comparator 0. */
    /*
     * phdcmpConfig.enableOutputPin  = false;
     * phdcmpConfig.outputSelect     = kPHD_OutputFiltered;
     * phdcmpConfig.invertOutput     = false;
     * phdcmpConfig.enableWindowMode = false;
     * phdcmpConfig.enableSampleMode = false;
     */
    PHD_GetDefaultComparatorConfig(&phdcmpConfig);

    /* Make comparator output available on external pin. */
    phdcmpConfig.enableOutputPin = true;
    PHD_ConfigComparator0(DEMO_PHD_BASE, &phdcmpConfig);

    /*
     * Connect virtual neutral to phase 1 and phase 2 input.
     * Virtual neutral will be applied to comparator negative input.
     */
    PHD_SetPhaseSelect(DEMO_PHD_BASE, (uint32_t)kPHD_Phase1 | (uint32_t)kPHD_Phase2);

    /* Init the LED. */
    LED_RED_INIT(LOGIC_LED_OFF);

    /* Enable comparator 0 interrupt request for both edges. */
    (void)EnableIRQ(DEMO_PHD_IRQ_ID);
    PHD_EnableComparator0Interrupts(DEMO_PHD_BASE, (uint32_t)kPHD_ComparatorRisingInterruptEnable |
                                                   (uint32_t)kPHD_ComparatorFallingInterruptEnable);

    /* Enable the comparator analog block as the last step. */
    PHD_EnableComparator(DEMO_PHD_BASE);

    while (true)
    {
    }
}
