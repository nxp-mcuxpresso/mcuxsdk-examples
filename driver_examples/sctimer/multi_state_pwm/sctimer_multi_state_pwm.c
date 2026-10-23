/*
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2016-2019 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "fsl_debug_console.h"
#include "board.h"
#include "app.h"
#include "fsl_sctimer.h"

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
    sctimer_config_t sctimerInfo;
    sctimer_pwm_signal_param_t pwmParam;
    uint32_t stateNumber;
    uint32_t periodEvent, pulseEventFirst, pulseEventSecond, eventNumberInput;
    uint32_t sctimerClock;

    /* Board pin, clock, debug console init */
    BOARD_InitHardware();

    PRINTF("MCUX SDK version: %s\r\n", MCUXSDK_VERSION_FULL_STR);

    sctimerClock = SCTIMER_CLK_FREQ;

    /* Print a note to terminal */
    PRINTF("\r\nSCTimer example to output edge-aligned PWM signal\r\n");
    PRINTF("\r\nWhen user presses a switch the PWM signal will be seen from Out %d  ",
           (uint32_t)DEMO_SECOND_SCTIMER_OUT);
    PRINTF("\r\nWhen user presses the switch again PWM signal on Out %d will turn off ",
           (uint32_t)DEMO_SECOND_SCTIMER_OUT);
    PRINTF("\r\nThe PWM signal from Out %d will remain active all the time ", (uint32_t)DEMO_FIRST_SCTIMER_OUT);

    /* Default configuration operates the counter in 32-bit mode */
    SCTIMER_GetDefaultConfig(&sctimerInfo);

    /* Initialize SCTimer module */
    SCTIMER_Init(DEMO_SCT_BASE_PTR, &sctimerInfo);

    stateNumber = SCTIMER_GetCurrentState(DEMO_SCT_BASE_PTR);

    /* Configure PWM params with frequency 24kHZ from first output */
    pwmParam.output           = DEMO_FIRST_SCTIMER_OUT;
    pwmParam.level            = kSCTIMER_HighTrue;
    pwmParam.dutyCyclePercent = 10;

    /* Schedule events in current state; State 0. Generate a 24 kHz PWM with 10% duty cycle from the first
     * out in the current state.
     */
    if (SCTIMER_SetupSharedPeriodPwm(DEMO_SCT_BASE_PTR, &pwmParam, kSCTIMER_EdgeAlignedPwm, 24000U, sctimerClock, &periodEvent,
                                     &pulseEventFirst) != kStatus_Success)
    {
        return -1;
    }

    /* Schedule an event to look for a rising edge on input 1 in this state */
    if (SCTIMER_CreateAndScheduleEvent(DEMO_SCT_BASE_PTR, kSCTIMER_InputRiseEvent, 0, kSCTIMER_Input_1, kSCTIMER_Counter_U,
                                       &eventNumberInput) == kStatus_Fail)
    {
        return -1;
    }

    /* Transition to next state when a rising edge is detected on input 1 */
    SCTIMER_SetupNextStateActionwithLdMethod(DEMO_SCT_BASE_PTR, stateNumber + 1, eventNumberInput, true);

    /* Go to next state; State 1 */
    SCTIMER_IncreaseState(DEMO_SCT_BASE_PTR);

    /* Schedule events in State 1. Generate a 24 kHz PWM with 50% duty cycle from the second Out in this new state. */
    pwmParam.output           = DEMO_SECOND_SCTIMER_OUT;
    pwmParam.dutyCyclePercent = 50;
    if (SCTIMER_SetupSharedPeriodPwm(DEMO_SCT_BASE_PTR, &pwmParam, kSCTIMER_EdgeAlignedPwm, 24000U, sctimerClock, &periodEvent,
                                     &pulseEventSecond) != kStatus_Success)
    {
        return -1;
    }

    /* Keep the first Out's PWM active in State 1 too. The shared period event and the first channel's
     * pulse event were enabled in State 0 only; re-schedule both into this state (the period event is
     * shared, so it must be enabled in every state that runs any channel of the group). */
    SCTIMER_ScheduleEvent(DEMO_SCT_BASE_PTR, periodEvent);
    SCTIMER_ScheduleEvent(DEMO_SCT_BASE_PTR, pulseEventFirst);

    /* Schedule an event to look for a rising edge on input 1 in this state */
    if (SCTIMER_CreateAndScheduleEvent(DEMO_SCT_BASE_PTR, kSCTIMER_InputRiseEvent, 0, kSCTIMER_Input_1, kSCTIMER_Counter_U,
                                       &eventNumberInput) == kStatus_Fail)
    {
        return -1;
    }

    /* Transition back to State 0 when a rising edge is detected on input 1. Back in State 0 only the
     * first output's PWM is active; the second output is off. */
    SCTIMER_SetupNextStateActionwithLdMethod(DEMO_SCT_BASE_PTR, stateNumber, eventNumberInput, true);

    /* Start the 32-bit unify timer */
    SCTIMER_StartTimer(DEMO_SCT_BASE_PTR, kSCTIMER_Counter_U);

    while (1)
    {
    }
}
