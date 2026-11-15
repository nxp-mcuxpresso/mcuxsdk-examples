/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/*${header:start}*/
#include "pin_mux.h"
#include "fsl_iomuxc.h"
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

    /* Route the demo pins to their GPIO function: SW1 (VBAT__GPIO4), SW2 (WAKE__GPIO0) and the USER_LED
     * (HSP__GPIO_0 pin 26 = PIO2_26). GPIO_PinInit/GPIO_PinWrite do not ungate the clocks. */
    CLOCK_EnableClock(kCLOCK_MAIN_iomuxc);
    CLOCK_EnableClock(kCLOCK_WAKE_iomuxc);
    CLOCK_EnableClock(kCLOCK_MAIN_hsp_rgpio0); /* HSP__GPIO_0: USER_LED */
    CLOCK_EnableClock(kCLOCK_WAKE_rgpio0);     /* WAKE__GPIO: SW2 */
    BOARD_InitBUTTONsPins();
    /* SW2 (PIO1_0) is muxed without a pull-up by BOARD_InitBUTTONsPins(); enable the pull-up (0xA0 = pull-up enable
    * and input buffer enable, as for SW1) so that it reads 1 when released. */
    IOMUXC_SetPin_Mux_Config(IOMUXC_PIO1_0_WAKE__GPIO_GPIO0, 0xA0U);
    BOARD_InitLEDsPins();

    BOARD_CreateGpioHandle();
}
/*${function:end}*/
