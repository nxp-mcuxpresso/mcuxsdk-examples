/*!
 * Copyright 2025-2026 NXP
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * \file board.c
 *
 */

/* -------------------------------------------------------------------------- */
/*                                  Includes                                  */
/* -------------------------------------------------------------------------- */
#include <stdint.h>

#include "fsl_common.h"
#include "board.h"
#include "fwk_platform.h"

/* -------------------------------------------------------------------------- */
/*                              Public functions                              */
/* -------------------------------------------------------------------------- */
#if (!defined(FPGA_TARGET) || (FPGA_TARGET == 0)) && \
    (defined(FRO192M0))
uint32_t BOARD_GetSystemCoreClockSel(void)
{
    return (FRO192M0->FROCCSR & FRO192M_FROCCSR_POSTDIV_SEL_MASK) >> FRO192M_FROCCSR_POSTDIV_SEL_SHIFT;
}
#endif

void BOARD_SystemCoreClockUpdate(void)
{
#if !defined(FPGA_TARGET) || (FPGA_TARGET == 0)
    SystemCoreClock = PLATFORM_GetNbuFreq();
#endif
}

uint32_t BOARD_GetSystemCoreClockFreq(void)
{
    BOARD_SystemCoreClockUpdate();
    return SystemCoreClock;
}
