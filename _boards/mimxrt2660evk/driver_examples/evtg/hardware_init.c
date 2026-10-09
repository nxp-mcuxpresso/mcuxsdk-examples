/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/*${header:start}*/
#include "pin_mux.h"
#include "board.h"
#include "app.h"
/*${header:end}*/

/*${function:start}*/
void IO_Config(void)
{
    /* XBAR and MODCON routing is now handled by BOARD_InitEVTGPins(). */
}

void BOARD_InitHardware(void)
{
    /* Board common setting: MPU, Power and Clock Tree, TRDC, and Debug Console init. */
    BOARD_CommonSetting();
    BOARD_InitEVTGPins();
    CLOCK_EnableClock(kCLOCK_MAIN_hsp_evtg0);
}
/*${function:end}*/
