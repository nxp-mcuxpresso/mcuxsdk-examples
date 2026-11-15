/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*
 * TrustZone configuration of the RT2660: SAU, TCM gate units and the MAIN, CMPT and WAKE TRDC.
 * The TRDC is configured only with trdc_1 driver calls, in the order of the TRDC driver example
 * (APP_SetTrdcGlobalConfig): access control policies, MRC regions, MBC blocks, global valid bits, then the
 * non-secure (NSE) regions on top, then the master domain assignment.
 *
 * MRC instances: MAIN: 0 = XSPI0, 1 = XSPI1, 2 = SRAMC. CMPT: 0 = SRAM0..2, 1 = CPU0 TCM, 2 = ROM, 3 = NPU TCM,
 * 4 = LLC.
 */

#include <string.h>
#include "fsl_common.h"
#include "fsl_trdc.h"
#include "fsl_debug_console.h"
#include "fsl_device_registers.h"
#include "tzm_config.h"
#include "board.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/

/* SAU regions. */
#define SAU_REGION_0_BASE 0x60400000U /* NS flash (XSPI0 NOR upper 4 MB) */
#define SAU_REGION_0_END  0x607FFFFFU
/*
 * NSC veneer table, top 4 KB of the secure ITCM (IDAU: NSC only in 0x1xxx_xxxx);
 * not used in this example but kept for consistency between TrustZone examples.
 */
#define SAU_REGION_1_BASE 0x1001F000U
#define SAU_REGION_1_END  0x1001FFFFU
#define SAU_REGION_2_BASE 0x00020000U /* NS ITCM, upper 128 KB */
#define SAU_REGION_2_END  0x0003FFFFU
#define SAU_REGION_3_BASE 0x20020000U /* NS DTCM, upper 128 KB */
#define SAU_REGION_3_END  0x2003FFFFU
#define SAU_REGION_4_BASE 0x22060000U /* NS SRAM0..2, upper 384 KB */
#define SAU_REGION_4_END  0x220BFFFFU
#define SAU_REGION_5_BASE 0x46210000U /* WAKE__GPIO */
#define SAU_REGION_5_END  0x4621FFFFU
#define SAU_REGION_6_BASE 0x43800000U /* HSP__GPIO_0 */
#define SAU_REGION_6_END  0x4380FFFFU

/* Size of each TCM and the offset where the normal world part starts. */
#define TZM_TCM_SIZE      0x40000U
#define TZM_TCM_NS_OFFSET 0x20000U

/* Region granularity of the MRCs. */
#define TZM_MRC_XSPI_GRANULE 0x4000U /* MAIN XSPI0 MRC: 16 KB */
#define TZM_MRC_SRAM_GRANULE 0x1000U /* CMPT SRAM MRC: 4 KB */
#define TZM_MRC_TCM_GRANULE  0x1000U /* CMPT CPU0 TCM MRC: 4 KB */

/* TRDC instances handled by the init loop. */
#define TZM_TRDC_MAIN  0U
#define TZM_TRDC_CMPT  1U
#define TZM_TRDC_WAKE  2U
#define TZM_TRDC_COUNT 3U

/* Number of slave memories of each MBC (slave memories 0..N-1 are configured). */
#define TZM_MAIN_MBC0_SLAVES 4U /* MAIN MBC0: peripherals */
#define TZM_MAIN_MBC1_SLAVES 3U /* MAIN MBC1: high speed peripherals (HSP) */
#define TZM_CMPT_MBC0_SLAVES 3U /* CMPT MBC0 */
#define TZM_WAKE_MBC0_SLAVES 2U /* WAKE MBC0 */

/* MBC instance, slave memory and block of the GPIOs of the demo. Block = (address - subsystem base) / 64 KB. */
#define TZM_MAIN_MBC_HSP        1U  /* MAIN MBC1 */
#define TZM_MAIN_HSP_GPIO_SLAVE 2U  /* MAIN MBC1 slave 2: HSP GPIO */
#define TZM_HSP_GPIO_0_BLOCK    0U  /* HSP__GPIO_0 (0x43800000): USER_LED, handed to the normal world */
#define TZM_WAKE_MBC_0          0U  /* WAKE MBC0 */
#define TZM_WAKE_MBC0_SLAVE_0   0U  /* WAKE MBC0 slave 0: WAKE__GPIO, VBAT__GPIO, ... */
#define TZM_WAKE_GPIO_BLOCK     33U /* WAKE__GPIO (0x46210000): SW2, handed to the normal world */
#define TZM_VBAT_GPIO_BLOCK     53U /* VBAT__GPIO (0x46350000): SW1, stays secure (not in s_nseBlocks) */

/* MRC / MBC access control policy slots (GLBAC). */
#define TZM_POLICY_ALL 1U /* secure and non-secure R/W/X */

/* MBC memory block that is marked non-secure (NSE) so that the normal world can reach it. */
typedef struct
{
    uint8_t trdc;  /* TZM_TRDC_xxx */
    uint8_t mbc;   /* MBC instance */
    uint8_t slave; /* slave memory of the MBC */
    uint8_t block; /* memory block of the slave memory */
} tzm_mbc_nse_block_t;

/* All other MBC memory blocks stay secure. */
static const tzm_mbc_nse_block_t s_nseBlocks[] = {
    {TZM_TRDC_MAIN, TZM_MAIN_MBC_HSP, TZM_MAIN_HSP_GPIO_SLAVE, TZM_HSP_GPIO_0_BLOCK},
    {TZM_TRDC_WAKE, TZM_WAKE_MBC_0, TZM_WAKE_MBC0_SLAVE_0, TZM_WAKE_GPIO_BLOCK},
};

/*******************************************************************************
 * Code
 ******************************************************************************/

/* Failure code stored in g_tzmStatus (read it with the debugger after a hang in TZM_Halt). */
#define TZM_ERR_TGU_GEOMETRY 0x2U
#define TZM_TGU_LUT_WORDS    16U

#if defined(__ICCARM__) || defined(__GNUC__)
__attribute__((section(".noinit")))
#endif
volatile uint32_t g_tzmStatus;

/* Fail closed: stop here, the TrustZone configuration is not valid. */
static void TZM_Halt(uint32_t code)
{
    g_tzmStatus |= code;
    for (;;)
    {
        __NOP();
    }
}

/* Number of slave memories of an MBC of a TRDC. */
static uint32_t TZM_GetMbcSlaveCount(uint32_t trdcIdx, uint32_t mbcIdx)
{
    uint32_t slaves;

    if (trdcIdx == TZM_TRDC_MAIN)
    {
        slaves = (mbcIdx == 0U) ? TZM_MAIN_MBC0_SLAVES : TZM_MAIN_MBC1_SLAVES;
    }
    else if (trdcIdx == TZM_TRDC_CMPT)
    {
        slaves = TZM_CMPT_MBC0_SLAVES;
    }
    else
    {
        slaves = TZM_WAKE_MBC0_SLAVES;
    }
    return slaves;
}

/* True if the memory block is listed in s_nseBlocks. */
static bool TZM_IsNseBlock(uint32_t trdcIdx, uint32_t mbcIdx, uint32_t slaveIdx, uint32_t blockIdx)
{
    uint32_t k;

    for (k = 0U; k < (sizeof(s_nseBlocks) / sizeof(s_nseBlocks[0])); k++)
    {
        if ((s_nseBlocks[k].trdc == trdcIdx) && (s_nseBlocks[k].mbc == mbcIdx) &&
            (s_nseBlocks[k].slave == slaveIdx) && (s_nseBlocks[k].block == blockIdx))
        {
            return true;
        }
    }
    return false;
}

/* Mark the upper part of a TCM as non-secure in its gate unit. */
static void TZM_ConfigTcmGate(volatile uint32_t *lut, uint32_t cfg)
{
    const uint32_t blkShift = (cfg & MEMSYSCTL_ITGU_CFG_BLKSZ_Msk) + 5U; /* block size = 2^(BLKSZ + 5) bytes */
    const uint32_t firstBlk = TZM_TCM_NS_OFFSET >> blkShift;
    const uint32_t endBlk   = TZM_TCM_SIZE >> blkShift;
    const uint32_t lutWords = (endBlk + 31U) / 32U;
    uint32_t blk;

    /* The LUT has TZM_TGU_LUT_WORDS words; the offset and the size must be multiples of the block size. */
    if ((endBlk == 0U) || (lutWords > TZM_TGU_LUT_WORDS) || ((TZM_TCM_NS_OFFSET & ((1UL << blkShift) - 1U)) != 0U) ||
        ((TZM_TCM_SIZE & ((1UL << blkShift) - 1U)) != 0U))
    {
        TZM_Halt(TZM_ERR_TGU_GEOMETRY);
    }

    for (blk = 0U; blk < TZM_TGU_LUT_WORDS; blk++)
    {
        lut[blk] = 0U;
    }
    for (blk = firstBlk; blk < endBlk; blk++)
    {
        lut[blk >> 5U] |= (1UL << (blk & 0x1FU));
    }
}

void BOARD_InitTEE(void)
{
    /* SAU configuration */

    /* Set SAU Control register: Disable SAU and All Secure */
    SAU->CTRL = 0;

    /* Region 0: NS flash */
    SAU->RNR  = 0;
    SAU->RBAR = SAU_REGION_0_BASE & SAU_RBAR_BADDR_Msk;
    SAU->RLAR = (SAU_REGION_0_END & SAU_RLAR_LADDR_Msk) | ((0U << SAU_RLAR_NSC_Pos) & SAU_RLAR_NSC_Msk) |
                ((1U << SAU_RLAR_ENABLE_Pos) & SAU_RLAR_ENABLE_Msk);

    /* Region 1: NSC veneer table */
    SAU->RNR  = 1;
    SAU->RBAR = SAU_REGION_1_BASE & SAU_RBAR_BADDR_Msk;
    SAU->RLAR = (SAU_REGION_1_END & SAU_RLAR_LADDR_Msk) | ((1U << SAU_RLAR_NSC_Pos) & SAU_RLAR_NSC_Msk) |
                ((1U << SAU_RLAR_ENABLE_Pos) & SAU_RLAR_ENABLE_Msk);

    /* Region 2: NS ITCM */
    SAU->RNR  = 2;
    SAU->RBAR = SAU_REGION_2_BASE & SAU_RBAR_BADDR_Msk;
    SAU->RLAR = (SAU_REGION_2_END & SAU_RLAR_LADDR_Msk) | ((0U << SAU_RLAR_NSC_Pos) & SAU_RLAR_NSC_Msk) |
                ((1U << SAU_RLAR_ENABLE_Pos) & SAU_RLAR_ENABLE_Msk);

    /* Region 3: NS DTCM */
    SAU->RNR  = 3;
    SAU->RBAR = SAU_REGION_3_BASE & SAU_RBAR_BADDR_Msk;
    SAU->RLAR = (SAU_REGION_3_END & SAU_RLAR_LADDR_Msk) | ((0U << SAU_RLAR_NSC_Pos) & SAU_RLAR_NSC_Msk) |
                ((1U << SAU_RLAR_ENABLE_Pos) & SAU_RLAR_ENABLE_Msk);

    /* Region 4: NS SRAM */
    SAU->RNR  = 4;
    SAU->RBAR = SAU_REGION_4_BASE & SAU_RBAR_BADDR_Msk;
    SAU->RLAR = (SAU_REGION_4_END & SAU_RLAR_LADDR_Msk) | ((0U << SAU_RLAR_NSC_Pos) & SAU_RLAR_NSC_Msk) |
                ((1U << SAU_RLAR_ENABLE_Pos) & SAU_RLAR_ENABLE_Msk);

    /* Region 5: NS WAKE__GPIO (without this the normal world has no access to SW2) */
    SAU->RNR  = 5;
    SAU->RBAR = SAU_REGION_5_BASE & SAU_RBAR_BADDR_Msk;
    SAU->RLAR = (SAU_REGION_5_END & SAU_RLAR_LADDR_Msk) | ((0U << SAU_RLAR_NSC_Pos) & SAU_RLAR_NSC_Msk) |
                ((1U << SAU_RLAR_ENABLE_Pos) & SAU_RLAR_ENABLE_Msk);

    /* Region 6: NS HSP__GPIO_0 (without this the normal world has no access to the USER_LED) */
    SAU->RNR  = 6;
    SAU->RBAR = SAU_REGION_6_BASE & SAU_RBAR_BADDR_Msk;
    SAU->RLAR = (SAU_REGION_6_END & SAU_RLAR_LADDR_Msk) | ((0U << SAU_RLAR_NSC_Pos) & SAU_RLAR_NSC_Msk) |
                ((1U << SAU_RLAR_ENABLE_Pos) & SAU_RLAR_ENABLE_Msk);

    /* Set SAU Control register: Enable SAU and All Secure (applied only if disabled) */
    SAU->CTRL = ((0U << SAU_CTRL_ALLNS_Pos) & SAU_CTRL_ALLNS_Msk) | ((1U << SAU_CTRL_ENABLE_Pos) & SAU_CTRL_ENABLE_Msk);

    __DSB();
    __ISB();

    /* Instruction and data gate units of the TCMs. */
    if ((MEMSYSCTL->ITGU_CFG & MEMSYSCTL_ITGU_CFG_PRESENT_Msk) != 0U)
    {
        TZM_ConfigTcmGate(MEMSYSCTL->ITGU_LUT, MEMSYSCTL->ITGU_CFG);
        MEMSYSCTL->ITGU_CTRL = MEMSYSCTL_ITGU_CTRL_DEREN_Msk | MEMSYSCTL_ITGU_CTRL_DBFEN_Msk;
    }
    if ((MEMSYSCTL->DTGU_CFG & MEMSYSCTL_DTGU_CFG_PRESENT_Msk) != 0U)
    {
        TZM_ConfigTcmGate(MEMSYSCTL->DTGU_LUT, MEMSYSCTL->DTGU_CFG);
        MEMSYSCTL->DTGU_CTRL = MEMSYSCTL_DTGU_CTRL_DEREN_Msk | MEMSYSCTL_DTGU_CTRL_DBFEN_Msk;
    }

    BOARD_InitTRDC();
}

void BOARD_InitTRDC(void)
{
    /* MRCs that are configured and the first region index not used by Regions (trdc 0 = MAIN, 1 = CMPT). */
    typedef struct
    {
        uint8_t trdc;
        uint8_t mrc;
        uint8_t firstFreeRegion;
    } mrc_used_t;

    /* Secure / non-secure regions on top of the global regions, written last so they win. */
    typedef struct
    {
        uint8_t trdc;
        uint8_t mrc;
        uint8_t region;
        uint8_t policy;
        bool nse;
        uint32_t granule;
        uint32_t start;
        uint32_t end;
    } mrcRegion_t;

    static const mrc_used_t usedMrcs[] = {
        {0U, (uint8_t)kTRDC_MAIN_MrcXSPI0, 2U},
        {1U, (uint8_t)kTRDC_CMPT_MrcSRAM0_1_2, 2U},
        {1U, (uint8_t)kTRDC_CMPT_MrcCPU0_TCM, 4U},
    };

    static const mrcRegion_t Regions[] = {
        /* MAIN XSPI0 NOR: normal world half (region 1) and secure half (region 0). */
        {0U, (uint8_t)kTRDC_MAIN_MrcXSPI0, 1U, TZM_POLICY_ALL, true, TZM_MRC_XSPI_GRANULE, 0x60400000U, 0x607FFFFFU},
        {0U, (uint8_t)kTRDC_MAIN_MrcXSPI0, 0U, TZM_POLICY_ALL, false, TZM_MRC_XSPI_GRANULE, 0x60000000U,
         0x603FFFFFU},
        /* CMPT SRAM0..2 */
        {1U, (uint8_t)kTRDC_CMPT_MrcSRAM0_1_2, 1U, TZM_POLICY_ALL, true, TZM_MRC_SRAM_GRANULE, 0x22060000U,
         0x220BFFFFU},
        {1U, (uint8_t)kTRDC_CMPT_MrcSRAM0_1_2, 0U, TZM_POLICY_ALL, false, TZM_MRC_SRAM_GRANULE, 0x22000000U,
         0x2205FFFFU},
        /* CMPT CPU0 TCM: ITCM (regions 0, 1) and DTCM (regions 2, 3) */
        {1U, (uint8_t)kTRDC_CMPT_MrcCPU0_TCM, 1U, TZM_POLICY_ALL, true, TZM_MRC_TCM_GRANULE, 0x00020000U, 0x0003FFFFU},
        {1U, (uint8_t)kTRDC_CMPT_MrcCPU0_TCM, 3U, TZM_POLICY_ALL, true, TZM_MRC_TCM_GRANULE, 0x20020000U, 0x2003FFFFU},
        {1U, (uint8_t)kTRDC_CMPT_MrcCPU0_TCM, 2U, TZM_POLICY_ALL, false, TZM_MRC_TCM_GRANULE, 0x20000000U,
         0x2001FFFFU},
        {1U, (uint8_t)kTRDC_CMPT_MrcCPU0_TCM, 0U, TZM_POLICY_ALL, false, TZM_MRC_TCM_GRANULE, 0x00000000U,
         0x0001EFFFU},
    };

    TRDC_Type *const trdcs[TZM_TRDC_COUNT] = {(TRDC_Type *)MAIN__TRDC_MGR, (TRDC_Type *)CMPT__TRDC_MGR,
                                              (TRDC_Type *)WAKE__TRDC_MGR};

    TRDC_Type *trdc;
    trdc_hardware_config_t hwConfig;
    trdc_memory_access_control_config_t memAccessConfig;
    trdc_mrc_region_descriptor_config_t mrcRegionConfig;
    trdc_slave_memory_hardware_config_t mbcHwConfig;
    trdc_mbc_memory_block_config_t mbcBlockConfig;
    uint32_t t;
    uint32_t i;
    uint32_t j;
    uint32_t m;
    uint32_t n;
    uint32_t mainDid;
    uint32_t cmptDid;
    uint32_t wakeDid;

    CLOCK_EnableClock(kCLOCK_MAIN_trdc);
    CLOCK_EnableClock(kCLOCK_CMPT_trdc);
    CLOCK_EnableClock(kCLOCK_WAKE_trdc);

    /* MAIN, CMPT and WAKE are configured alike: policies, MRC regions (WAKE has none), MBC blocks, global valid. */
    for (t = 0U; t < TZM_TRDC_COUNT; t++)
    {
        trdc = trdcs[t];

        TRDC_Init(trdc);

        /* 1. Get the hardware configuration of the TRDC. */
        TRDC_GetHardwareConfig(trdc, &hwConfig);

        /*
         * 2. Control policies of the MBC and MRC access control registers. Slots 0 and 1 are both written with
         * all access: the boot ROM leaves blocks and regions (for example the TRDC registers themselves) on
         * slot 0, so a no access policy there would lock the core out of the TRDC.
         */
        (void)memset(&memAccessConfig, 0, sizeof(memAccessConfig));

        /* Policy ALL: all access modes, secure and non-secure. */
        memAccessConfig.nonsecureUsrX  = 1U;
        memAccessConfig.nonsecureUsrW  = 1U;
        memAccessConfig.nonsecureUsrR  = 1U;
        memAccessConfig.nonsecurePrivX = 1U;
        memAccessConfig.nonsecurePrivW = 1U;
        memAccessConfig.nonsecurePrivR = 1U;
        memAccessConfig.secureUsrX     = 1U;
        memAccessConfig.secureUsrW     = 1U;
        memAccessConfig.secureUsrR     = 1U;
        memAccessConfig.securePrivX    = 1U;
        memAccessConfig.securePrivW    = 1U;
        memAccessConfig.securePrivR    = 1U;

        for (i = 0U; i < hwConfig.mbcNumber; i++)
        {
            TRDC_MbcSetMemoryAccessConfig(trdc, &memAccessConfig, (uint8_t)i, 0U);
            TRDC_MbcSetMemoryAccessConfig(trdc, &memAccessConfig, (uint8_t)i, TZM_POLICY_ALL);
        }

        for (i = 0U; i < hwConfig.mrcNumber; i++)
        {
            TRDC_MrcSetMemoryAccessConfig(trdc, &memAccessConfig, (uint8_t)i, 0U);
            TRDC_MrcSetMemoryAccessConfig(trdc, &memAccessConfig, (uint8_t)i, TZM_POLICY_ALL);
        }

        /*
         * 3. Secure / non-secure regions (the NSE bit marks the normal world part), every domain. Start and end
         * are aligned to the granule of the MRC (16 KB for XSPI0, 4 KB for SRAM and TCM): bits below the granule
         * do not read back and would fail the driver read-back check.
         */
        for (i = 0U; i < (sizeof(Regions) / sizeof(Regions[0])); i++)
        {
            if (Regions[i].trdc != t)
            {
                continue;
            }
            (void)memset(&mrcRegionConfig, 0, sizeof(mrcRegionConfig));
            mrcRegionConfig.memoryAccessControlSelect = Regions[i].policy;
            mrcRegionConfig.valid                     = true;
            mrcRegionConfig.nseEnable                 = Regions[i].nse;
            mrcRegionConfig.mrcIdx                    = Regions[i].mrc;
            mrcRegionConfig.regionIdx                 = Regions[i].region;
            mrcRegionConfig.startAddr                 = Regions[i].start & ~(Regions[i].granule - 1U);
            mrcRegionConfig.endAddr                   = Regions[i].end & ~(Regions[i].granule - 1U);
            for (j = 0U; j < hwConfig.domainNumber; j++)
            {
                mrcRegionConfig.domainIdx = j;
                TRDC_MrcSetRegionDescriptorConfig(trdc, &mrcRegionConfig);
            }
        }

        /* Invalidate the regions the boot ROM left behind (they would overlap the regions above). */
        (void)memset(&mrcRegionConfig, 0, sizeof(mrcRegionConfig)); /* valid = false */
        for (i = 0U; i < (sizeof(usedMrcs) / sizeof(usedMrcs[0])); i++)
        {
            if (usedMrcs[i].trdc != t)
            {
                continue;
            }
            mrcRegionConfig.mrcIdx = usedMrcs[i].mrc;
            n                      = TRDC_GetMrcRegionNumber(trdc, usedMrcs[i].mrc);
            for (j = 0U; j < hwConfig.domainNumber; j++)
            {
                mrcRegionConfig.domainIdx = j;
                for (m = usedMrcs[i].firstFreeRegion; m < n; m++)
                {
                    mrcRegionConfig.regionIdx = m;
                    TRDC_MrcSetRegionDescriptorConfig(trdc, &mrcRegionConfig);
                }
            }
        }

        TRDC_SetMrcGlobalValid(trdc);

        /*
         * 4. Every memory block of every MBC slave memory: policy ALL, every domain. NSE is off, except for the
         * blocks listed in s_nseBlocks (the GPIOs of the demo).
         */
        (void)memset(&mbcBlockConfig, 0, sizeof(mbcBlockConfig));
        mbcBlockConfig.memoryAccessControlSelect = TZM_POLICY_ALL;
        mbcBlockConfig.nseEnable                 = false;
        for (i = 0U; i < hwConfig.mbcNumber; i++)
        {
            mbcBlockConfig.mbcIdx = i;
            for (j = 0U; j < hwConfig.domainNumber; j++)
            {
                mbcBlockConfig.domainIdx = j;
                for (m = 0U; m < TZM_GetMbcSlaveCount(t, i); m++)
                {
                    TRDC_GetMbcHardwareConfig(trdc, &mbcHwConfig, (uint8_t)i, (uint8_t)m);
                    if (mbcHwConfig.blockNum == 0U)
                    {
                        continue;
                    }
                    mbcBlockConfig.slaveMemoryIdx = m;
                    for (n = 0U; n < mbcHwConfig.blockNum; n++)
                    {
                        mbcBlockConfig.nseEnable      = TZM_IsNseBlock(t, i, m, n);
                        mbcBlockConfig.memoryBlockIdx = n;
                        TRDC_MbcSetMemoryBlockConfig(trdc, &mbcBlockConfig);
                    }
                }
            }
        }
        TRDC_SetMbcGlobalValid(trdc);
    }

    /* ---- Initiator (master) domain assignment of the non-processor masters ---- */
    mainDid = TRDC_GetCurrentMasterDomainId(trdcs[0]);
    cmptDid = TRDC_GetCurrentMasterDomainId(trdcs[1]);
    wakeDid = TRDC_GetCurrentMasterDomainId(trdcs[2]);

    {
        trdc_non_processor_domain_assignment_t nonSecure;
        trdc_non_processor_domain_assignment_t passThrough;

        TRDC_GetDefaultNonProcessorDomainAssignment(&nonSecure);
        nonSecure.privilegeAttr = kTRDC_MasterPrivilege;
        nonSecure.secureAttr    = kTRDC_ForceNonSecure;
        passThrough             = nonSecure;
        passThrough.secureAttr  = kTRDC_MasterSecure; /* use the bus attribute of the master */

        nonSecure.domainId   = (uint8_t)mainDid;
        passThrough.domainId = (uint8_t)mainDid;
        for (i = (uint32_t)kTRDC_MAIN_MasterEDMA5Ch0_1; i <= (uint32_t)kTRDC_MAIN_MasterMEDMA3Ch30_31; i++)
        {
            TRDC_SetNonProcessorDomainAssignment(trdcs[0], (uint8_t)i, &nonSecure);
        }
        TRDC_SetNonProcessorDomainAssignment(trdcs[0], (uint8_t)kTRDC_MAIN_MasterDAP_AHBP, &passThrough);
        TRDC_SetNonProcessorDomainAssignment(trdcs[0], (uint8_t)kTRDC_MAIN_MasterWAKE_SS, &passThrough);

        nonSecure.domainId   = (uint8_t)cmptDid;
        passThrough.domainId = (uint8_t)cmptDid;
        TRDC_SetNonProcessorDomainAssignment(trdcs[1], (uint8_t)kTRDC_CMPT_MasterLLC_RD, &passThrough);
        TRDC_SetNonProcessorDomainAssignment(trdcs[1], (uint8_t)kTRDC_CMPT_MasterLLC_WR, &passThrough);
        TRDC_SetNonProcessorDomainAssignment(trdcs[1], (uint8_t)kTRDC_CMPT_MasterNPU, &nonSecure);

        /* WAKE TRDC: its eDMA masters are normal world masters. The CM85 has no master entry here, it arrives with
         * the domain it already presents, which the per-domain MBC loop above covers. */
        nonSecure.domainId = (uint8_t)wakeDid;
        for (i = (uint32_t)kTRDC_WAKE_MasterWEDMA3Ch0_1; i <= (uint32_t)kTRDC_WAKE_MasterWEDMA3Ch0_4; i++)
        {
            TRDC_SetNonProcessorDomainAssignment(trdcs[2], (uint8_t)i, &nonSecure);
        }
    }

    /*
     * Keep the current DID, use the MDA DID, and use the bus attribute (kTRDC_MasterSecure = pass-through) so
     * secure and non-secure code keep their own attribute.
     */
    {
        trdc_processor_domain_assignment_t cpu;

        TRDC_GetDefaultProcessorDomainAssignment(&cpu);
        cpu.domainId       = (uint8_t)cmptDid;
        cpu.domainIdSelect = kTRDC_DidMda;
        cpu.secureAttr     = kTRDC_MasterSecure;
        cpu.lock           = false;

        TRDC_SetProcessorDomainAssignment(trdcs[1], (uint8_t)kTRDC_CMPT_MasterCPU0_AXIM, 0U, &cpu);
        TRDC_SetProcessorDomainAssignment(trdcs[1], (uint8_t)kTRDC_CMPT_MasterCPU0_AHBP, 0U, &cpu);

        TRDC_SetDacGlobalValid(trdcs[1]);
    }

    /*--------------------------------------------------------------------
     - Pins: GPIO pin and interrupt control security configuration (as the RT700 demo does)
     -------------------------------------------------------------------*/
    /* Possible values for every pin:
     *  0b0    Secure only
     *  0b1    Non-secure allowed
     * Every pin starts secure-only; the demo hands SW2 and the LED over at run time with
     * GPIO_EnablePinControlNonSecure(). The GPIO registers are only accessible with the clock gate on, and this
     * runs before the board clocks are configured, so the gates are enabled here first. VBAT__GPIO has no gate. */
    {
        GPIO_Type *const gpios[] = {HSP__GPIO_0, HSP__GPIO_1, HSP__GPIO_2, HSP__GPIO_3,
                                    HSP__GPIO_4, WAKE__GPIO,  VBAT__GPIO};
        uint32_t g;

        CLOCK_EnableClock(kCLOCK_MAIN_hsp_rgpio0);
        CLOCK_EnableClock(kCLOCK_MAIN_hsp_rgpio1);
        CLOCK_EnableClock(kCLOCK_MAIN_hsp_rgpio2);
        CLOCK_EnableClock(kCLOCK_MAIN_hsp_rgpio3);
        CLOCK_EnableClock(kCLOCK_MAIN_hsp_rgpio4);
        CLOCK_EnableClock(kCLOCK_WAKE_rgpio0);

        for (g = 0U; g < (sizeof(gpios) / sizeof(gpios[0])); g++)
        {
            gpios[g]->PCNS = 0U;
            gpios[g]->PCNP = 0U;
            gpios[g]->ICNS = 0U;
            gpios[g]->ICNP = 0U;
        }
    }

    /*--------------------------------------------------------------------
     - Interrupts: Interrupt security configuration
     -------------------------------------------------------------------*/
    /* Possible values for every interrupt:
     *  0b0    Secure
     *  0b1    Non-secure */
    uint8_t itns_idx;

    for (itns_idx = 0U; itns_idx < 16; itns_idx++)
    {
        NVIC->ITNS[itns_idx] = 0U;
    }

    /* ---- Global options (SCB security bits, FPU access for the normal world) ---- */
    SCB->AIRCR = (SCB->AIRCR & 0x00009FF7U) | 0x05FA0000U;
    SCB->SCR &= 0xFFFFFFF7U;
    SCB->SHCSR &= 0xFFF7FFFFU;
    SCB->NSACR = 0x00000C03U;
    ICB->CPPWR = 0U;
}

void BOARD_InitTrustZone(void)
{
    BOARD_RequestTRDC();
    BOARD_InitTEE();
}
