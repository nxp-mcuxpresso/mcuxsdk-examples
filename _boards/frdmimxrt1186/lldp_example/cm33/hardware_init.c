/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "pin_mux.h"
#include "clock_config.h"
#include "board.h"
#include "app.h"

void BOARD_InitHardware(void)
{
    BOARD_ConfigMPU();
    BOARD_InitBootPins();
    BOARD_InitNETPins();     /* RGMII + MDIO pins of the switch ports */
    BOARD_InitBootClocks();
    BOARD_InitDebugConsole();
    BOARD_NETC_Init();       /* MII mode, PHY addresses, IERB lock */
}
