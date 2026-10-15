/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/*${header:start}*/
#include "pin_mux.h"
#include "fsl_clock.h"
#include "fsl_reset.h"
#include "board.h"
#include "app.h"
#include "mcmgr.h"
#include "fsl_rpu.h"
#include "fsl_rpu_protected_regs.h"
/*${header:end}*/

/*******************************************************************************
 * Definitions
 ******************************************************************************/
/*${function:start}*/
void BOARD_InitHardware(void)
{
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitDEBUG_UARTPins();
    BOARD_InitDebugConsole();

    /* Open the NSS (Neural Subsystem) power/clock domain so that NSS RAM
     * (e.g. the secondary-core boot image destination at CORE1_BOOT_ADDRESS) is
     * accessible, and so that mcmgr_start_core_internal() can later release
     * CM55SYS (cpu1) out of reset.
     *
     * 1. Open the NSS domain at the top-level CGU. NSS_CLKENSET/NSS_RSTENCLR are
     *    RPU-protected (see RPU_CGU_PROTECTED_REGS() in fsl_rpu_protected_regs.h),
     *    so these go through RPU_WriteReg().
     * 2. Enable the NSS-INTERNAL clocks (NSS__CGU, a second clock/reset controller
     *    living inside the NSS domain itself). Without this, the top-level gate
     *    above is open but the NSS-internal bus clock is still disabled, so any
     *    CPU bus access to NSS RAM (e.g. a memcpy into CORE1_BOOT_ADDRESS) hangs
     *    waiting on a clock that never arrives -- this was confirmed on hardware
     *    to be the root cause of such a hang. NSS__CGU is not RPU-protected
     *    (only CGU/DSWM/PMRC/OCOTP/ADSS/MTR are), so RPU_WriteReg() here is just
     *    a safe, uniform plain write. */
    RPU_WriteReg(&CGU->NSS_CLKENSET, 0xFFFFFFFFu);
    RPU_WriteReg(&CGU->NSS_RSTENCLR, 0xFFFFFFFFu);
    RPU_WriteReg(&NSS__CGU->CLKENSET, 0xFFFFFFFFu);
    RPU_WriteReg(&NSS__CGU->RSTENCLR, 0xFFFFFFFFu);
}


#ifdef CORE1_IMAGE_COPY_TO_RAM
uint32_t get_core1_image_size(void)
{
    uint32_t image_size;
#if defined(__CC_ARM) || defined(__ARMCC_VERSION)
    image_size = (uint32_t)&Image$$CORE1_REGION$$Length;
#elif defined(__ICCARM__)
#pragma section = "__core1_image"
    image_size = (uint32_t)__section_end("__core1_image") - (uint32_t)&core1_image_start;
#elif defined(__GNUC__)
    image_size = (uint32_t)core1_image_size;
#endif
    return image_size;
}
#endif

/*${function:end}*/
