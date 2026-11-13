/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*
 * FreeRTOS run-time-stats timer for mimxrt2660evk: the STM (HSP__STM) is a free-running
 * 32-bit counter prescaled to 1 MHz (RT2660 has no OSTIMER/UTICK).
 */

#include "stm_config.h"
#include "fsl_stm.h"
#include "fsl_clock.h"
#include "hal_debug.h"

void vConfigureTimerForRunTimeStats(void)
{
    stm_config_t config;
    uint32_t clk_hz = CLOCK_GetRootClockFreq(kCLOCK_Root_MAIN_main_clk_divided);
    uint32_t prescale_div = clk_hz / 1000000U;

    STM_GetDefaultConfig(&config);
    config.enableIRQ = false;
    config.enableRunInDebug = true;

    if ((prescale_div == 0U) || (prescale_div > 256U))
    {
        /* the 8-bit prescaler cannot produce 1 MHz from this clock */
        MPP_LOGE("stm_config: main_clk_divided=%u Hz cannot be evenly "
                 "divided to 1MHz by STM's 8-bit prescaler",
                 (unsigned int)clk_hz);
        for (;;)
        {
        }
    }

    config.prescale = (uint8_t)(prescale_div - 1U);

    STM_Init(HSP__STM, &config);
    STM_StartTimer(HSP__STM);
}

unsigned long vGetTimerForRunTimeStats(void)
{
    return (unsigned long)STM_GetTimerCount(HSP__STM);
}
