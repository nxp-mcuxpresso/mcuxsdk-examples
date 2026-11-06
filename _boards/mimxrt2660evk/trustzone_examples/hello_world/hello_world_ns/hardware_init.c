/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*${header:start}*/
#include "pin_mux.h"
#include "clock_config.h"
#include "board.h"
/*${header:end}*/

/*${function:start}*/
void BOARD_InitHardware(void)
{
    /* The secure world owns clocks, pins, TRDC and the debug console. */
}

/* The default SystemInit() calls BOARD_EarlyInit(), which touches secure-only resources. */
void SystemInit(void)
{
}
/*${function:end}*/
