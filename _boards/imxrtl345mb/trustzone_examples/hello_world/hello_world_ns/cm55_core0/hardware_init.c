/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/*${header:start}*/
#include "board.h"
/*${header:end}*/

/*${function:start}*/
/* The secure application owns clocks, pins and the debug console; the
 * non-secure application prints through the non-secure callable functions. */
void BOARD_InitHardware(void)
{
}

/* The secure application has already set up the core (FPU access, caches). */
void SystemInit(void)
{
}
/*${function:end}*/
