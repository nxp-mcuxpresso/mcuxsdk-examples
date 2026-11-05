/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "fsl_common.h"
#include "tzm_config.h"

static void TZM_SetSauRegion(uint32_t region, uint32_t base, uint32_t end, bool nsc)
{
    SAU->RNR  = region;
    SAU->RBAR = base & SAU_RBAR_BADDR_Msk;
    SAU->RLAR = (end & SAU_RLAR_LADDR_Msk) | (nsc ? SAU_RLAR_NSC_Msk : 0U) | SAU_RLAR_ENABLE_Msk;
}

void BOARD_InitTrustZone(void)
{
    /* SAU: everything outside the regions below stays secure. The IDAU marks
     * 0x00000000-0x1FFFFFFF non-secure and, above, the addresses with bit 28 set
     * secure, so the secure TCM aliases (0x1xxxxxxx code, 0x3xxxxxxx data) need no
     * region. */
    SAU->CTRL = 0U;
    TZM_SetSauRegion(0U, SAU_REGION_NS_ITCM_BASE, SAU_REGION_NS_ITCM_END, false);
    TZM_SetSauRegion(1U, SAU_REGION_NSC_BASE, SAU_REGION_NSC_END, true);
    TZM_SetSauRegion(2U, SAU_REGION_NS_DTCM_BASE, SAU_REGION_NS_DTCM_END, false);
    __DSB();
    __ISB();
    SAU->CTRL = SAU_CTRL_ENABLE_Msk;

    /* TCM gate units: the non-secure halves of the ITCM and the DTCM. The boot
     * ROM leaves the block filter disabled; disable it while the LUT changes. */
    MEMSYSCTL->ITGU_CTRL &= ~MEMSYSCTL_ITGU_CTRL_DBFEN_Msk;
    MEMSYSCTL->DTGU_CTRL &= ~MEMSYSCTL_DTGU_CTRL_DBFEN_Msk;
    __DSB();
    for (uint32_t i = 0U; i < ARRAY_SIZE(MEMSYSCTL->ITGU_LUT); i++)
    {
        MEMSYSCTL->ITGU_LUT[i] = 0U;
        MEMSYSCTL->DTGU_LUT[i] = 0U;
    }
    MEMSYSCTL->ITGU_LUT[0] = TZM_TGU_NS_BLOCKS;
    MEMSYSCTL->DTGU_LUT[0] = TZM_TGU_NS_BLOCKS;
    MEMSYSCTL->ITGU_CTRL |= MEMSYSCTL_ITGU_CTRL_DBFEN_Msk;
    MEMSYSCTL->DTGU_CTRL |= MEMSYSCTL_DTGU_CTRL_DBFEN_Msk;
    __DSB();
    __ISB();

    /* All interrupts stay secure: the non-secure application uses none. */
    for (uint32_t i = 0U; i < ARRAY_SIZE(NVIC->ITNS); i++)
    {
        NVIC->ITNS[i] = 0U;
    }
}
