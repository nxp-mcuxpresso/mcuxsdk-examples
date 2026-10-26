/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "fsl_debug_console.h"
#include "board.h"
#include "app.h"
#include "fsl_phd.h"
#include "fsl_hscmp.h"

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
    hscmp_config_t hscmpConfig;
    hscmp_dac_config_t hscmpDacConfig;

    /* Initialize hardware. */
    BOARD_InitHardware();

    LOG_INFO("MCUX SDK version: %s\r\n", MCUXSDK_VERSION_FULL_STR);

    LOG_INFO("PHD Interrupt Example.\r\n");
    LOG_INFO("The example compare PHD external input with internal DAC reference.\r\n");
    LOG_INFO("LED turns on when the input rises above the DAC reference, ");
    LOG_INFO("and turns off when it falls below.\r\n");

    /*
     * Initialize HSCMP to provide the internal DAC reference voltage for PHD.
     * The HSCMP comparator itself is not used; only its DAC output is routed
     * to PHD as the virtual neutral reference via PHASECTRL[INTSEL].
     */
    /*
     * hscmpConfig.enableStopMode      = false;
     * hscmpConfig.enableOutputPin     = false;
     * hscmpConfig.useUnfilteredOutput = false;
     * hscmpConfig.enableInvertOutput  = false;
     * hscmpConfig.hysteresisMode      = kHSCMP_HysteresisLevel0;
     * hscmpConfig.powerMode           = kHSCMP_LowSpeedPowerMode;
     */
    HSCMP_GetDefaultConfig(&hscmpConfig);

    hscmpConfig.enableComparator = false;
#if (defined(FSL_FEATURE_HSCMP_HAS_FUNC_CLK_SEL) && FSL_FEATURE_HSCMP_HAS_FUNC_CLK_SEL)
    hscmpConfig.funcClockSel = DEMO_HSCMP_FUNC_CLK_SEL;
#endif
    /* Init the HSCMP module. */
    HSCMP_Init(DEMO_HSCMP_BASE, &hscmpConfig);

    /* Configure the HSCMP internal DAC to output half of the reference voltage. */
    hscmpDacConfig.DACValue =
        ((HSCMP_DCR_DAC_DATA_MASK >> HSCMP_DCR_DAC_DATA_SHIFT) >> 1U); /* Half of reference voltage. */
    hscmpDacConfig.enableDacOutput = false;
#if (defined(FSL_FEATURE_HSCMP_HAS_DAC_STOP_EN) && FSL_FEATURE_HSCMP_HAS_DAC_STOP_EN)
    hscmpDacConfig.enableDacStopMode = false;
#endif
    HSCMP_SetDACConfig(DEMO_HSCMP_BASE, &hscmpDacConfig);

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

    /*
     * Disable virtual resistor network and connect virtual neutral to the
     * HSCMP internal DAC output (INTSEL = 1). DAC output will be applied
     * to comparator negative input.
     */
    phdConfig.enableVirtualNetwork  = false;
    phdConfig.enableInternalNeutral = true;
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
