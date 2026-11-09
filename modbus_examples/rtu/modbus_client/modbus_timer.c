/*
 * Copyright 2025 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdint.h>

/* ----------------------- Modbus includes ----------------------------------*/
#include "mb.h"
#include "mb_m.h"
#include "mbport.h"
#include "mbrtu.h"

#include "fsl_tpm.h"
#include "fsl_cache.h"
#include "fsl_lpuart.h"
#include "app.h"
#include "port.h"

/* ----------------------- static functions ---------------------------------*/
static void prvvTIMERExpiredISR( void );
static uint32_t timerT35Us;
static uint32_t configuredPeriodUs;

static void prvStartTimer(uint32_t periodUs)
{
    if (configuredPeriodUs != 0)
    {
        TPM_StopTimer(BOARD_TPM);
    }
    if (configuredPeriodUs != periodUs)
    {
        tpm_config_t config;
        TPM_GetDefaultConfig(&config);
        config.prescale = TPM_CalculateCounterClkDiv(BOARD_TPM, 1000000U / periodUs, TPM_SOURCE_CLOCK);
        TPM_Init(BOARD_TPM, &config);
        TPM_SetTimerPeriod(BOARD_TPM, USEC_TO_COUNT(periodUs, TPM_SOURCE_CLOCK / (1U << config.prescale)));
        configuredPeriodUs = periodUs;
    }
    BOARD_TPM->CNT = 0;
    TPM_ClearStatusFlags(BOARD_TPM, kTPM_TimeOverflowFlag);
    IRQ_ClearPendingIRQ(BOARD_TPM_IRQ_NUM);
    TPM_EnableInterrupts(BOARD_TPM, kTPM_TimeOverflowInterruptEnable);
    EnableIRQ(BOARD_TPM_IRQ_NUM);
    TPM_StartTimer(BOARD_TPM, kTPM_SystemClock);
}

/* ----------------------- Start implementation -----------------------------*/
void BOARD_TPM_HANDLER(void)
{
    /* Clear interrupt flag.*/
    TPM_ClearStatusFlags(BOARD_TPM, kTPM_TimeOverflowFlag);
    prvvTIMERExpiredISR();
    SDK_ISR_EXIT_BARRIER;
}

BOOL
xMBMasterPortTimersInit( USHORT usTimerT35_50us )
{
        timerT35Us = (uint32_t)usTimerT35_50us * 50U;
        configuredPeriodUs = 0;
        return timerT35Us > 0 && timerT35Us <= 1000000U;
}

void vMBMasterPortTimersConvertDelayEnable()
{
        vMBMasterSetCurTimerMode(MB_TMODE_CONVERT_DELAY);
        prvStartTimer(MB_MASTER_DELAY_US_CONVERT);
}

void vMBMasterPortTimersRespondTimeoutEnable()
{
        vMBMasterSetCurTimerMode(MB_TMODE_RESPOND_TIMEOUT);
        prvStartTimer(MB_MASTER_TIMEOUT_US_RESPOND);
}

void vMBMasterPortTimersT35Enable()
{
    /* Set current timer mode, don't change it.*/
    vMBMasterSetCurTimerMode(MB_TMODE_T35);
    prvStartTimer(timerT35Us);
}

void vMBMasterPortTimersDisable()
{
    TPM_StopTimer(BOARD_TPM);
    /* Disable any pending timers. */
    TPM_ClearStatusFlags(BOARD_TPM, kTPM_TimeOverflowFlag);
    TPM_DisableInterrupts(BOARD_TPM, kTPM_TimeOverflowInterruptEnable);
    DisableIRQ(BOARD_TPM_IRQ_NUM);
    IRQ_ClearPendingIRQ(BOARD_TPM_IRQ_NUM);
}

/* Create an ISR which is called whenever the timer has expired. This function
 * must then call pxMBPortCBTimerExpired( ) to notify the protocol stack that
 * the timer has expired.
 */
static void prvvTIMERExpiredISR( void )
{
    ( void )xMBMasterRTUTimerExpired(  );
}

