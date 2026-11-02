/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/*${header:start}*/
#include "pin_mux.h"
#include "board.h"
#include "fsl_iomuxc.h"
/*${header:end}*/

/*${function:start}*/
void BOARD_InitHardware(void)
{
    /* Board common setting: MPU, Power and Clock Tree, TRDC, and Debug Console init. */
    BOARD_CommonSetting();

    /* Route the TDET tamper pins: PIO0_2 as TAMPER0, PIO0_3 as TAMPER1. */
    IOMUXC_SetPin_Mux_Config(IOMUXC_PIO0_2_VBAT__TDET_TAMPER0, IOMUXC_PIO_IBENA_MASK);
    IOMUXC_SetPin_Mux_Config(IOMUXC_PIO0_3_VBAT__TDET_TAMPER1, IOMUXC_PIO_IBENA_MASK);
}
/*${function:end}*/
