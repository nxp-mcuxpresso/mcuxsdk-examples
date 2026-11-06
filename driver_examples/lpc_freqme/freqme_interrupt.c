/*
 * Copyright 2021, 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include "fsl_common.h"
#include "fsl_debug_console.h"
#include "fsl_freqme.h"
#if !(defined(FSL_FEATURE_FREQME_HAS_CLOCK_SOURCE_SELECT) && FSL_FEATURE_FREQME_HAS_CLOCK_SOURCE_SELECT)
#include "fsl_inputmux.h"
#endif

#include "board.h"
#include "app.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/
#ifndef DEMO_CLOCK_SOURCE_COUNT
#define DEMO_CLOCK_SOURCE_COUNT 3U
#endif

/*******************************************************************************
 * Prototypes
 ******************************************************************************/

/* Measure target clock's frequency. */
static void DEMO_DoFreqMeasurement(void);
/* Measure reference clock's pulse. */
static void DEMO_DoPulseMeasurement(void);
/* Select clock source. */
static void DEMO_SetTargetClock(freqme_operate_mode_t mode);
/* Get pulse polarity from user input. */
static freqme_pulse_polarity_t DEMO_GetPulsePolarity(void);
/* Get reference clock scale factor from user input. */
static uint32_t DEMO_GetReferenceClockScaleFactor(void);
/*******************************************************************************
 * Variables
 ******************************************************************************/
static const char *g_freqClockNameArray[DEMO_CLOCK_SOURCE_COUNT] = DEMO_FREQ_TAR_CLOCK_SOURCE_NAME;
static const char *g_pulseClockNameArray[DEMO_CLOCK_SOURCE_COUNT] = DEMO_PULSE_TAR_CLOCK_SOURCE_NAME;

#if (defined(FSL_FEATURE_FREQME_HAS_CLOCK_SOURCE_SELECT) && FSL_FEATURE_FREQME_HAS_CLOCK_SOURCE_SELECT)
static const uint32_t g_freqClockSourceSignalArray[DEMO_CLOCK_SOURCE_COUNT] =
    DEMO_FREQ_TAR_CLOCK_SOURCE_SIGNAL;
static const uint32_t g_pulseClockSourceSignalArray[DEMO_CLOCK_SOURCE_COUNT] =
    DEMO_PULSE_TAR_CLOCK_SOURCE_SIGNAL;
#else
static const inputmux_connection_t g_freqClockSourceSignalArray[DEMO_CLOCK_SOURCE_COUNT] =
    DEMO_FREQ_TAR_CLOCK_SOURCE_SIGNAL;
static const inputmux_connection_t g_pulseClockSourceSignalArray[DEMO_CLOCK_SOURCE_COUNT] =
    DEMO_PULSE_TAR_CLOCK_SOURCE_SIGNAL;
#endif

volatile bool g_measurementCompleted = false;
volatile bool g_errorOccurred        = false;
/*******************************************************************************
 * Code
 ******************************************************************************/

void FREQME_IRQHANDLER(void)
{
    if (FREQME_GetInterruptStatusFlags(DEMO_FREQME) &
        (kFREQME_UnderflowInterruptStatusFlag | kFREQME_OverflowInterruptStatusFlag))
    {
        FREQME_ClearInterruptStatusFlags(DEMO_FREQME,
                                         (kFREQME_UnderflowInterruptStatusFlag | kFREQME_OverflowInterruptStatusFlag));
        g_errorOccurred        = true;
        g_measurementCompleted = true;
        return;
    }
    if ((FREQME_GetInterruptStatusFlags(DEMO_FREQME) & kFREQME_ReadyInterruptStatusFlag) != 0UL)
    {
        FREQME_ClearInterruptStatusFlags(DEMO_FREQME, kFREQME_ReadyInterruptStatusFlag);
        g_measurementCompleted = true;
    }
}

int main(void)
{
    char inputCh;

    BOARD_InitHardware();

    PRINTF("MCUX SDK version: %s\r\n", MCUXSDK_VERSION_FULL_STR);
    PRINTF("FREQME Interrupt Example!\r\n");

#if !(defined(FSL_FEATURE_FREQME_HAS_CLOCK_SOURCE_SELECT) && FSL_FEATURE_FREQME_HAS_CLOCK_SOURCE_SELECT)
    INPUTMUX_Init(INPUTMUX);
#endif

    EnableIRQ(Freqme_IRQn);
    while (1)
    {
        PRINTF("Please select operate mode...\r\n");
        PRINTF("\tA -- Frequency Measurement Mode.\r\n");
        PRINTF("\tB -- Pulse Width Measurement Mode.\r\n");
        PRINTF("Operate mode: ");

        inputCh = GETCHAR();

        if ((inputCh >= 'a') && (inputCh <= 'z'))
        {
            inputCh -= 'a' - 'A';
        }
        PRINTF("%c \r\n", inputCh);

        switch (inputCh)
        {
            case 'A':
            {
                DEMO_DoFreqMeasurement();
                break;
            }
            case 'B':
            {
                DEMO_DoPulseMeasurement();
                break;
            }
            default:
            {
                PRINTF("Wrong input, please retry!\r\n");
                break;
            }
        }
    }
}

static void DEMO_DoFreqMeasurement(void)
{
    freq_measure_config_t config;
    uint32_t targetFreq = 0UL;
    uint32_t refClkScaleFactor = 0U;

    PRINTF("Frequency Measurement Mode Selected!\r\n");

    FREQME_DeInit(DEMO_FREQME);

    /*
     * config->operateMode = kFREQME_FreqMeasurementMode;
     * config->operateModeAttribute.refClkScaleFactor = 0U;
     * config->enableContinuousMode                   = false;
     * config->startMeasurement                       = false;
     */
    FREQME_GetDefaultConfig(&config);
    FREQME_Init(DEMO_FREQME, &config);

    FREQME_SetMaxExpectedValue(DEMO_FREQME, DEMO_MAXEXPECTVALUE);
    FREQME_SetMinExpectedValue(DEMO_FREQME, DEMO_MINEXPECTVALUE);

    /* Get target clock selection from the user. */
    DEMO_SetTargetClock(kFREQME_FreqMeasurementMode);

    /* 
     * Set reference clock source for Frequency Measurement mode.
     * In Frequency Measurement mode, FREQME counts target clock pulses that occurs during 
     * the time defined by 2^CTRL_W[REF_SCALE] periods of the reference clock, so recommend
     * to set the reference clock frequency greater than target clock frequency.
     */
#if (defined(FSL_FEATURE_FREQME_HAS_CLOCK_SOURCE_SELECT) && FSL_FEATURE_FREQME_HAS_CLOCK_SOURCE_SELECT)
    FREQME_SetReferenceClk(DEMO_FREQME, DEMO_FREQ_REF_CLK_SOURCE);
#else
    INPUTMUX_AttachSignal(INPUTMUX, 0UL, DEMO_FREQ_REF_CLK_SOURCE);
#endif

    /* Get reference clock scaling factor from the user. */
    refClkScaleFactor = DEMO_GetReferenceClockScaleFactor();
    FREQME_SetReferenceClkScaleValue(DEMO_FREQME, refClkScaleFactor);

    FREQME_EnableInterrupts(
        DEMO_FREQME, kFREQME_ReadyInterruptEnable | kFREQME_UnderflowInterruptEnable | kFREQME_OverflowInterruptEnable);
    FREQME_StartMeasurementCycle(DEMO_FREQME);

    while (!g_measurementCompleted)
    {
    }
    g_measurementCompleted = false;
    if (g_errorOccurred)
    {
        PRINTF("Error Occurred! please retry by changing reference clock scaling factor.\r\n");
        g_errorOccurred = false;
    }
    else
    {
        targetFreq = FREQME_CalculateTargetClkFreq(DEMO_FREQME, DEMO_REF_CLK_FREQ);
        PRINTF("Target clock frequency is %d Hz.\r\n", targetFreq);
    }
}

static void DEMO_DoPulseMeasurement(void)
{
    freq_measure_config_t config;
    freqme_pulse_polarity_t pulsePolarity;
    PRINTF("Pulse Width Measurement Mode.\r\n");
    uint32_t pulseCount;

    FREQME_DeInit(DEMO_FREQME);

    /*
     * config->operateMode = kFREQME_FreqMeasurementMode;
     * config->operateModeAttribute.refClkScaleFactor = 0U;
     * config->enableContinuousMode                   = false;
     * config->startMeasurement                       = false;
     */
    FREQME_GetDefaultConfig(&config);
    config.operateMode = kFREQME_PulseWidthMeasurementMode;
    FREQME_Init(DEMO_FREQME, &config);

    FREQME_SetMaxExpectedValue(DEMO_FREQME, DEMO_MAXEXPECTVALUE);
    FREQME_SetMinExpectedValue(DEMO_FREQME, DEMO_MINEXPECTVALUE);

    /* Get target clock selection from the user. */
    DEMO_SetTargetClock(kFREQME_PulseWidthMeasurementMode);

    /* 
     * Set reference clock source for Pulse Measurement mode.
     * In Pulse Width Measurement mode, FREQME counts target clock pulses while the reference 
     * clock is in a specific state (high or low), so the reference clock frequency must less
     * than target clock frequency.
     * By combining the known duration of the reference clock's high or low period with the
     * counted target pulses, the target clock frequency can be calculated.
     * If the reference clock has a high period of 1 ms and 1000 target pulses occur during
     * that time, the target frequency is 1 MHz.
     */
#if (defined(FSL_FEATURE_FREQME_HAS_CLOCK_SOURCE_SELECT) && FSL_FEATURE_FREQME_HAS_CLOCK_SOURCE_SELECT)
    FREQME_SetReferenceClk(DEMO_FREQME, DEMO_PULSE_REF_CLK_SOURCE);
#else
    INPUTMUX_AttachSignal(INPUTMUX, 0UL, DEMO_PULSE_REF_CLK_SOURCE);
#endif

    /* Get pulse polarity from the user. */
    pulsePolarity = DEMO_GetPulsePolarity();
    FREQME_SetPulsePolarity(DEMO_FREQME, pulsePolarity);

    FREQME_EnableInterrupts(
        DEMO_FREQME, kFREQME_ReadyInterruptEnable | kFREQME_UnderflowInterruptEnable | kFREQME_OverflowInterruptEnable);
    FREQME_StartMeasurementCycle(DEMO_FREQME);

    while (!g_measurementCompleted)
    {
    }
    g_measurementCompleted = false;
    if (g_errorOccurred)
    {
        PRINTF("Error Occurred! please retry by changing reference clock scaling factor.\r\n");
        g_errorOccurred = false;
    }
    else
    {
        pulseCount = FREQME_GetMeasurementResult(DEMO_FREQME);
        PRINTF("Pulse count is %d.\r\n", pulseCount);
    }
}

static void DEMO_SetTargetClock(freqme_operate_mode_t mode)
{
    uint8_t i;
    char chInput;

    while (1)
    {
        PRINTF("Please select the target clock:\r\n");
        for (i = 0U; i < DEMO_CLOCK_SOURCE_COUNT; i++)
        {
            if (mode == kFREQME_FreqMeasurementMode)
            {                
                PRINTF("\t\t%c -- %s\r\n", 'A' + i, g_freqClockNameArray[i]);
            }
            else
            {
                PRINTF("\t\t%c -- %s\r\n", 'A' + i, g_pulseClockNameArray[i]);
            }
        }
        PRINTF("Target clock: ");
        chInput = GETCHAR();
        if ((chInput >= 'a') && (chInput <= 'z'))
        {
            chInput -= 'a' - 'A';
        }
        PRINTF("%c \r\n", chInput);
        chInput -= 'A';
        if (chInput < DEMO_CLOCK_SOURCE_COUNT)
        {
#if (defined(FSL_FEATURE_FREQME_HAS_CLOCK_SOURCE_SELECT) && FSL_FEATURE_FREQME_HAS_CLOCK_SOURCE_SELECT)
            if (mode == kFREQME_FreqMeasurementMode)
            {
                FREQME_SetTargetClk(DEMO_FREQME, g_freqClockSourceSignalArray[(uint8_t)chInput]);
            }
            else
            {
                FREQME_SetTargetClk(DEMO_FREQME, g_pulseClockSourceSignalArray[(uint8_t)chInput]);
            }
#else
            if (mode == kFREQME_FreqMeasurementMode)
            {
                INPUTMUX_AttachSignal(INPUTMUX, 0UL, g_freqClockSourceSignalArray[(uint8_t)chInput]);
            }
            else
            {
                INPUTMUX_AttachSignal(INPUTMUX, 0UL, g_pulseClockSourceSignalArray[(uint8_t)chInput]);
            }
#endif
            break;
        }
        else
        {
            PRINTF("Wrong Input Please Retry!\r\n");
            continue;
        }
    }
}

static uint32_t DEMO_GetReferenceClockScaleFactor(void)
{
    char chInput;
    uint8_t scaleFactor;
    for (;;)
    {
        scaleFactor = 0UL;
        PRINTF("Please input the scale factor of reference clock(Ranges from 0 to 31).\r\n");
        PRINTF("Please end line with CR+LF.\r\n");
        while (1)
        {
            chInput = GETCHAR();
            if ((chInput >= '0') && (chInput <= '9'))
            {
                PUTCHAR(chInput);
                chInput -= '0';
                scaleFactor = scaleFactor * 10U + chInput;
            }
            if (chInput == 0x0D)
            {
                chInput = GETCHAR();
                if (chInput == 0x0A)
                {
                    break;
                }
            }
        }
        PRINTF("\r\n");
        if (scaleFactor > 31U)
        {
            PRINTF("Wrong Scale Factor Input, Please Retry!\r\n");
            continue;
        }
        else
        {
            return scaleFactor;
        }
    }
}

static freqme_pulse_polarity_t DEMO_GetPulsePolarity(void)
{
    char chInput;

    for (;;)
    {
        PRINTF("Please select pulse polarity.\r\n");
        PRINTF("\t\tA -- High Period\r\n");
        PRINTF("\t\tB -- Low Period\r\n");
        PRINTF("Pulse polarity: ");
        chInput = GETCHAR();

        if ((chInput >= 'a') && (chInput <= 'z'))
        {
            chInput -= 'a' - 'A';
        }
        PRINTF("%c \r\n", chInput);
        if (chInput > 'B')
        {
            PRINTF("Wrong Pulse Polarity Input, Please Retry!\r\n");
            continue;
        }
        else
        {
            return (freqme_pulse_polarity_t)(chInput - 'A'); 
        }
    }
}
