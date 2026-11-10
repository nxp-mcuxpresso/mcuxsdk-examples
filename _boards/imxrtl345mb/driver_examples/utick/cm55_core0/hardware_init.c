/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/*${header:start}*/
#include "pin_mux.h"
#include "clock_config.h"
#include "board.h"
#include "fsl_common.h"
/*${header:end}*/

/********************** End of forword declaration. ***************/

/*${function:start}*/
void BOARD_InitHardware(void)
{
    BOARD_InitBootClocks();
    BOARD_InitDEBUG_UARTPins();
    BOARD_InitDebugConsole();

    /* 20 MHz clock is attached, update the divider if that changes */
    CLOCK_EnableClock(kCLOCK_UtickPeriph);
    CLOCK_SetClockDiv(kCLOCK_DivUtick, 20U);
}
/*${function:end}*/
