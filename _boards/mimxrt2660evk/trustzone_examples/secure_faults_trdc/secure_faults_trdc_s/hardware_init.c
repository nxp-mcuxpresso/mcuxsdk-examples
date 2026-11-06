/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/*${header:start}*/
#include "pin_mux.h"
#include "board.h"
#include "fsl_power.h"
#include "tzm_config.h"
/*${header:end}*/

/*${function:start}*/
void BOARD_InitHardware(void)
{
#if defined(BOARD_USE_PF9453) && BOARD_USE_PF9453
    /* MUST run before POWER_Init()/BOARD_InitBootClocks() ramps the core to HP - VDD_CORE
     * must already be at its HP set point when that ramp happens. */
    BOARD_InitPmicSupply();
#endif
    BOARD_ConfigMPU();
    POWER_Init();
    BOARD_InitBootClocks();
    BOARD_InitDEBUG_UARTPins();
    BOARD_InitDebugConsole();
    BOARD_CreateGpioHandle();

    /* Drop stale TRDC errors (boot / init accesses) so they do not hide the one of the test case. */
    APP_ClearTrdcErr();
}
/*${function:end}*/
