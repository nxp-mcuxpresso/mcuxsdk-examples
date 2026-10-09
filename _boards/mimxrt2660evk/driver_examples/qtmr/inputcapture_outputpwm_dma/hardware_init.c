/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/*${header:start}*/
#include "pin_mux.h"
#include "board.h"
#include "fsl_xbar.h"
/*${header:end}*/

/*${function:start}*/
void BOARD_InitHardware(void)
{
    /* Board common setting: MPU, Power and Clock Tree, TRDC, and Debug Console init. */
    BOARD_CommonSetting();
    BOARD_InitQTMRPins();

    /* Output path: QTMR0_OUT1 -> XBAR2 -> XBAR0_IN3 -> XBAR0_OUT1 -> PIO3_1 (XBAR0_INOUT01).
     * XBAR2 clock, XBAR2 routing, and XBAR0 input path are handled by BOARD_InitQTMRPins().
     * Connect XBAR2_OUT1 to XBAR0_OUT1 to drive PIO3_1. */
    XBAR_SetSignalsConnection(kHSP__XBAR_0_InputHspXbar2Out1, kHSP__XBAR_0_OutputHspXbar0Out1);
}
/*${function:end}*/
