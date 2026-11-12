/*
 * Copyright 2025-2026 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "fsl_common.h"
#include "fsl_debug_console.h"
#include "board.h"
#include "pin_mux.h"
#include "fsl_power.h"
#include "fsl_llc.h"
#if defined(SDK_I2C_BASED_COMPONENT_USED) && SDK_I2C_BASED_COMPONENT_USED
#include "fsl_lpi2c.h"
#endif /* SDK_I2C_BASED_COMPONENT_USED */
#if defined(BOARD_USE_PF9453) && BOARD_USE_PF9453
#include "fsl_pf9453.h"
#endif /* BOARD_USE_PF9453 */
#include "fsl_iomuxc.h"
#include "pin_mux.h"

#if defined(FSL_SDK_DRIVER_QUICK_ACCESS_DISABLE) && (FSL_SDK_DRIVER_QUICK_ACCESS_DISABLE != 0)
#error "RT2660 XSPI clock hooks require QuickAccess code and data."
#endif

/*******************************************************************************
 * Code
 ******************************************************************************/
/* Force these helpers into the RAM hooks; the QuickAccess code macro adds
 * noinline on GCC/Armclang and must not be used on these definitions. */
__STATIC_FORCEINLINE void BOARD_QuiesceXSPI(XSPI_Type *controller)
{
    uint32_t i;

    controller->SPTRCLR |= XSPI_SPTRCLR_PREFETCH_DIS_MASK;
    controller->SPTRCLR |= XSPI_SPTRCLR_ABRT_CLR_MASK;
    __DSB();
    __ISB();
    for (i = 0U;
         ((controller->SR & (XSPI_SR_BUSY_MASK | XSPI_SR_AHB_ACC_MASK | XSPI_SR_IP_ACC_MASK)) != 0U) &&
             (i < 1000000U);
         i++)
    {
    }
    controller->MCR |= XSPI_MCR_MDIS_MASK;
    __DSB();
    __ISB();
}

AT_QUICKACCESS_SECTION_CODE(__WEAK status_t BOARD_PreClockToolXSPIClockHook(void))
{
    XSPI_Type *volatile xspiBase[2] = {MAIN__XSPI_0, MAIN__XSPI_1};
    volatile clock_ip_name_t xspiClockGate[2] = {kCLOCK_MAIN_xspi0, kCLOCK_MAIN_xspi1};
    volatile clock_root_t xspiPeripheralRoot[2] = {kCLOCK_Root_CGU_PERI_ROOTCLK0, kCLOCK_Root_CGU_PERI_ROOTCLK1};
    volatile uint32_t xspiRootInput[2] = {kCLOCK_PERI0_ClockRoot_BASE, kCLOCK_PERI1_ClockRoot_BASE};
    /* MAIN CCM clock-root indices: XSPI0 = 1, XSPI1 = 2. */
    volatile const uint32_t xspiClockRootIndex[2] = {1U, 2U};
    volatile uint32_t xspiClockRootInput[2] = {kCLOCK_XSPI0_ClockRoot_MAIN_PERI0_DIV2,
                                             kCLOCK_XSPI1_ClockRoot_MAIN_PERI1_DIV2};
    XSPI_Type *controller;
    clock_root_t peripheralRoot;
    uint32_t clockGate;
    uint32_t samplingTap;
    uint32_t instance;
    uint32_t v;
    bool controllerWasEnabled[2];
    bool dCacheWasEnabled;
    bool iCacheWasEnabled;
    uint32_t savedLlcControl;
    volatile uint32_t savedDllControl[2];
    volatile uint32_t savedPrefetchPolicy[2];
    volatile status_t switchStatus = kStatus_Success;
    /* Clear SHUTDOWN along with the mux/dividers; never stop the clock roots. */
    volatile const uint32_t rootControlFields = CCM_SLICE_CONTROL_MUX_MASK | CCM_SLICE_CONTROL_DIV_MASK |
                                                CCM_SLICE_CONTROL_SND_DIV_MASK | CCM_SLICE_CONTROL_SHUTDOWN_MASK;
    volatile const uint32_t prefetchPolicyFields = XSPI_SPTRCLR_PREFETCH_DIS_MASK | XSPI_SPTRCLR_STREAM_EN_MASK |
                                                   XSPI_SPTRCLR_OSD4GBIT_MASK | XSPI_SPTRCLR_OS4GASFT_MASK;
    volatile const uint32_t parkedRootHz = 192000000U / 2U;

    /* Keep the tested FRO divider, sampling and DLL policy for live memories. */
    for (instance = 0U; instance < 2U; instance++)
    {
        controller = xspiBase[instance];
        clockGate = (uint32_t)xspiClockGate[instance];
        controllerWasEnabled[instance] =
            ((MAIN__CCM->CGC_ROOT[clockGate - (uint32_t)kCLOCK_MAIN_START].SLICE_CONTROL &
              CCM_SLICE_CONTROL_LPCG_CFG_MASK) != 0U);
        savedDllControl[instance] = 0U;
        savedPrefetchPolicy[instance] = 0U;
        if (!controllerWasEnabled[instance])
        {
            continue;
        }
        controllerWasEnabled[instance] = (controller->MCR & XSPI_MCR_MDIS_MASK) == 0U;
        if (!controllerWasEnabled[instance])
        {
            continue;
        }
        savedDllControl[instance] = controller->DLLCR[0];
        savedPrefetchPolicy[instance] = controller->SPTRCLR & prefetchPolicyFields;
        if (((controller->MCR & (XSPI_MCR_DDR_EN_MASK | XSPI_MCR_X16_EN_MASK)) != 0U) &&
            ((savedDllControl[instance] & XSPI_DLLCR_SLV_EN_MASK) == 0U))
        {
            return kStatus_InvalidArgument;
        }
    }

    /* Prevent speculative fills from caching data sampled during the clock/DLL transition. */
    dCacheWasEnabled = (SCB->CCR & SCB_CCR_DC_Msk) != 0U;
    iCacheWasEnabled = (SCB->CCR & SCB_CCR_IC_Msk) != 0U;
    if (dCacheWasEnabled)
    {
        SCB_DisableDCache();
    }
    if (iCacheWasEnabled)
    {
        SCB_DisableICache();
    }
    savedLlcControl = CMPT__LLC->CCUCTCR;
    CMPT__LLC->CCUCTCR = savedLlcControl & ~(LLC_CCUCTCR_LOOKUPEN_MASK | LLC_CCUCTCR_FILLEN_MASK);
    __DSB();
    __ISB();

    /* Establish the reference's BASE source before parking either XSPI path. */
    v = (SYSCON__CCM->CLOCK_ROOT[kCLOCK_Root_CGU_BASE_CLK].SLICE_CONTROL & ~rootControlFields) |
        CCM_SLICE_CONTROL_MUX(kCLOCK_BASE_ClockRoot_FRO_192M);
    SYSCON__CCM->CLOCK_ROOT[kCLOCK_Root_CGU_BASE_CLK].SLICE_CONTROL = v;
    __DSB();
    __ISB();
    (void)SYSCON__CCM->CLOCK_ROOT[kCLOCK_Root_CGU_BASE_CLK].SLICE_CONTROL;

    for (instance = 0U; instance < 2U; instance++)
    {
        controller = xspiBase[instance];
        if (controllerWasEnabled[instance])
        {
            BOARD_QuiesceXSPI(controller);
        }
    }
    /* Preserve /1 PERI roots and /1, /2 XSPI clock roots: nominal 96 MHz. */
    for (instance = 0U; instance < 2U; instance++)
    {
        peripheralRoot = xspiPeripheralRoot[instance];

        v = (SYSCON__CCM->CLOCK_ROOT[peripheralRoot].SLICE_CONTROL & ~rootControlFields) |
            CCM_SLICE_CONTROL_MUX(xspiRootInput[instance]);
        SYSCON__CCM->CLOCK_ROOT[peripheralRoot].SLICE_CONTROL = v;
        __DSB();
        __ISB();
        (void)SYSCON__CCM->CLOCK_ROOT[peripheralRoot].SLICE_CONTROL;

        v = (MAIN__CCM->CLOCK_ROOT[xspiClockRootIndex[instance]].SLICE_CONTROL & ~rootControlFields) |
            CCM_SLICE_CONTROL_MUX(xspiClockRootInput[instance]) | CCM_SLICE_CONTROL_SND_DIV(2U - 1U);
        MAIN__CCM->CLOCK_ROOT[xspiClockRootIndex[instance]].SLICE_CONTROL = v;
        __DSB();
        __ISB();
        (void)MAIN__CCM->CLOCK_ROOT[xspiClockRootIndex[instance]].SLICE_CONTROL;
    }
    /* Restore every participating memory before returning to NOR/PSRAM. SMPR is changed
     * under MDIS, but DLL calibration needs the module's reference clock on. */
    for (instance = 0U; instance < 2U; instance++)
    {
        controller = xspiBase[instance];
        if (!controllerWasEnabled[instance])
        {
            continue;
        }
        samplingTap = ((controller->MCR & (XSPI_MCR_DDR_EN_MASK | XSPI_MCR_X16_EN_MASK)) != 0U) ?
                          FSL_FEATURE_XSPI_DLL_REF_VALUE_DDR_DELAY_TAP_NUM :
                          FSL_FEATURE_XSPI_DLL_REF_VALUE_SDR_DELAY_TAP_NUM;
        controller->SMPR = (controller->SMPR & ~XSPI_SMPR_DLLFSMPFA_MASK) | XSPI_SMPR_DLLFSMPFA(samplingTap);
        /* The enabled module supplies the reference clock for DLL calibration. */
        controller->MCR &= ~XSPI_MCR_MDIS_MASK;
        __DSB();
        __ISB();
        if ((savedDllControl[instance] & XSPI_DLLCR_SLV_EN_MASK) != 0U)
        {
            savedDllControl[instance] &= ~(XSPI_DLLCR_FREQEN_MASK | XSPI_DLLCR_SLV_UPD_MASK);
            if (parkedRootHz >= FSL_FEATURE_XSPI_DLL_REF_VALUE_AUTOUPDATE_FREQ_THRESHOLD)
            {
                savedDllControl[instance] |= XSPI_DLLCR_FREQEN_MASK;
            }
            /* Observe a fresh unlock/lock transition rather than accepting a
             * lock bit left over from the previous clock. Keep all other saved
             * DLL policy bits; only range/update handling is adjusted here. */
            controller->DLLCR[0] = 0U;
            __DSB();
            while ((controller->DLLSR & XSPI_DLLSR_SLVA_LOCK_MASK) != 0U)
            {
            }
            controller->DLLCR[0] = savedDllControl[instance] | XSPI_DLLCR_SLV_UPD_MASK;
            if ((savedDllControl[instance] & XSPI_DLLCR_DLLEN_MASK) != 0U)
            {
                controller->DLLCR[0] = savedDllControl[instance];
            }
            while ((controller->DLLSR & XSPI_DLLSR_SLVA_LOCK_MASK) == 0U)
            {
            }
            if ((controller->DLLSR & (XSPI_DLLSR_DLLA_FINE_UNDERFLOW_MASK | XSPI_DLLSR_DLLA_RANGE_ERR_MASK)) != 0U)
            {
                switchStatus = kStatus_Fail;
            }
            controller->DLLCR[0] = savedDllControl[instance];
        }
        /* Restore persistent prefetch policy, not the abort command bit. The
         * XSPI1 serial-domain reset below does not issue a memory-device reset. */
        controller->SPTRCLR = savedPrefetchPolicy[instance];
        if ((instance == 1U) && ((controller->MCR & (XSPI_MCR_DDR_EN_MASK | XSPI_MCR_X16_EN_MASK)) != 0U))
        {
            controller->MCR |= XSPI_MCR_SWRSTSD_MASK;
            __DSB();
            controller->MCR &= ~XSPI_MCR_SWRSTSD_MASK;
        }
    }
    __DSB();
    __ISB();
    CMPT__LLC->CCUCTCR = savedLlcControl;
    __DSB();
    __ISB();
    if (iCacheWasEnabled)
    {
        SCB_EnableICache();
    }
    if (dCacheWasEnabled)
    {
        SCB_EnableDCache();
    }
    return switchStatus;
}

AT_QUICKACCESS_SECTION_CODE(__WEAK status_t BOARD_PostClockToolXSPIClockHook(
    const clock_root_config_t *xspi0RootConfig, uint32_t xspi0Hz,
    const clock_root_config_t *xspi1RootConfig, uint32_t xspi1Hz))
{
    XSPI_Type *volatile xspiBase[2] = {MAIN__XSPI_0, MAIN__XSPI_1};
    volatile clock_ip_name_t xspiClockGate[2] = {kCLOCK_MAIN_xspi0, kCLOCK_MAIN_xspi1};
    volatile clock_root_t xspiRootClock[2] = {kCLOCK_Root_MAIN_xspi0_fclk_divided,
                                           kCLOCK_Root_MAIN_xspi1_fclk_divided};
    /* MAIN CCM clock-root indices: XSPI0 = 1, XSPI1 = 2. */
    volatile const uint32_t xspiClockRootIndex[2] = {1U, 2U};
    const clock_root_config_t *volatile xspiRootConfig[2] = {xspi0RootConfig, xspi1RootConfig};
    XSPI_Type *controller;
    const clock_root_config_t *rootConfig;
    clock_root_t xspiClockRoot;
    uint32_t clockGate;
    uint32_t xspiClockRootControl;
    bool livePsram;
    volatile clock_root_config_t requestedRoots[2];
    volatile uint32_t requestedRootHz[2];
    volatile clock_name_t inputClockSource;
    volatile uint32_t inputClockHz;
    volatile uint32_t calculatedRootHz[2];
    volatile status_t switchStatus = kStatus_Success;
    uint32_t instance;
    uint32_t i;
    bool controllerWasEnabled[2];
    bool dCacheWasEnabled;
    bool iCacheWasEnabled;
    uint32_t savedLlcControl;
    volatile const uint32_t rootControlFields = CCM_SLICE_CONTROL_MUX_MASK | CCM_SLICE_CONTROL_DIV_MASK |
                                                CCM_SLICE_CONTROL_SND_DIV_MASK | CCM_SLICE_CONTROL_SHUTDOWN_MASK;
    if ((xspi0RootConfig == NULL) || (xspi1RootConfig == NULL))
    {
        return kStatus_InvalidArgument;
    }
    /* Root objects may be in the Flash being switched. Finish all reads
     * now and keep the by-value Hz arguments in local RAM as well. After this
     * loop, never dereference either caller pointer again. The final linked
     * copy instructions/callees/literals must also satisfy the RAM contract. */
    requestedRootHz[0] = xspi0Hz;
    requestedRootHz[1] = xspi1Hz;
    for (instance = 0U; instance < 2U; instance++)
    {
        rootConfig = xspiRootConfig[instance];
        requestedRoots[instance].clockShutdown = rootConfig->clockShutdown;
        requestedRoots[instance].mux = rootConfig->mux;
        requestedRoots[instance].div = rootConfig->div;
        requestedRoots[instance].sndDiv = rootConfig->sndDiv;
        if (requestedRoots[instance].clockShutdown || (requestedRoots[instance].div == 0U) ||
            (requestedRoots[instance].sndDiv == 0U))
        {
            return kStatus_InvalidArgument;
        }
    }
    __COMPILER_BARRIER();
    __DSB();
    /* Compare both XSPI clock-root targets before changing either controller.
     * Valid SDK mux/divider settings and ready upstream clocks are supplied by
     * Clock Tool; this is not another upstream precondition-validation pass.
     * Controller participation and saved policies are local to this invocation;
     * no clock-gated or disabled instance is initialized as a side effect. */
    for (instance = 0U; instance < 2U; instance++)
    {
        controller = xspiBase[instance];
        clockGate = (uint32_t)xspiClockGate[instance];
        xspiClockRoot = xspiRootClock[instance];
        controllerWasEnabled[instance] =
            ((MAIN__CCM->CGC_ROOT[clockGate - (uint32_t)kCLOCK_MAIN_START].SLICE_CONTROL &
              CCM_SLICE_CONTROL_LPCG_CFG_MASK) != 0U) &&
            ((controller->MCR & XSPI_MCR_MDIS_MASK) == 0U);
        /* Mux 0 means the instance's PERI0/1 path; muxes 1/2/3 share the
         * MAINPFDX/SYSPLL inputs. Resolve the requested XSPI clock root. */
        inputClockSource = CLOCK_GetRootClockSource(xspiClockRoot, requestedRoots[instance].mux);
        if (inputClockSource == kCLOCK_SRC_Invalid)
        {
            return kStatus_InvalidArgument;
        }
        inputClockHz = CLOCK_GetClockSrcFreq(inputClockSource);
        if (inputClockHz == 0U)
        {
            return kStatus_Fail;
        }
        /* The SDK input already includes upstream dividers.
         * Apply only actual leaf factors, using sequential integer
         * truncation. This is post-SND_DIV Hz, not a 2x or pin measurement. */
        calculatedRootHz[instance] =
            (inputClockHz / requestedRoots[instance].div) / requestedRoots[instance].sndDiv;
        if (calculatedRootHz[instance] != requestedRootHz[instance])
        {
            return kStatus_InvalidArgument;
        }
    }
    dCacheWasEnabled = (SCB->CCR & SCB_CCR_DC_Msk) != 0U;
    iCacheWasEnabled = (SCB->CCR & SCB_CCR_IC_Msk) != 0U;
    if (dCacheWasEnabled)
    {
        SCB_DisableDCache();
    }
    if (iCacheWasEnabled)
    {
        SCB_DisableICache();
    }
    savedLlcControl = CMPT__LLC->CCUCTCR;
    CMPT__LLC->CCUCTCR = savedLlcControl & ~(LLC_CCUCTCR_LOOKUPEN_MASK | LLC_CCUCTCR_FILLEN_MASK);
    __DSB();
    __ISB();

    /* Pre returns with memory running on FRO, so quiesce it again before switching. */
    for (instance = 0U; instance < 2U; instance++)
    {
        controller = xspiBase[instance];
        if (!controllerWasEnabled[instance])
        {
            continue;
        }
        BOARD_QuiesceXSPI(controller);
    }
    /* Commit only MAIN XSPI0/1 clock roots. Clock Tool owns BASE/PERI/PLL.
     * Convert actual factors to hardware factor-minus-one fields here. */
    for (instance = 0U; instance < 2U; instance++)
    {
        controller = xspiBase[instance];
        xspiClockRootControl =
            MAIN__CCM->CLOCK_ROOT[xspiClockRootIndex[instance]].SLICE_CONTROL & ~rootControlFields;
        xspiClockRootControl |= CCM_SLICE_CONTROL_MUX(requestedRoots[instance].mux) |
                                CCM_SLICE_CONTROL_DIV((uint32_t)requestedRoots[instance].div - 1U) |
                                CCM_SLICE_CONTROL_SND_DIV((uint32_t)requestedRoots[instance].sndDiv - 1U);
        MAIN__CCM->CLOCK_ROOT[xspiClockRootIndex[instance]].SLICE_CONTROL = xspiClockRootControl;
        __DSB();
        __ISB();
        (void)MAIN__CCM->CLOCK_ROOT[xspiClockRootIndex[instance]].SLICE_CONTROL;
        if (!controllerWasEnabled[instance])
        {
            continue;
        }
        livePsram = (instance == 1U) && ((controller->MCR & XSPI_MCR_X16_EN_MASK) != 0U);
        /* Match the reference's SysPLL DLL sequence for ROM-initialized PSRAM. */
        if (livePsram)
        {
            controller->DLLCR[0] = 0U;
            controller->DLLCR[0] = 0xC260001CU;
            for (i = 0U; ((controller->DLLSR & XSPI_DLLSR_SLVA_LOCK_MASK) == 0U) && (i < 100000U); i++)
            {
            }
            if ((controller->DLLSR & XSPI_DLLSR_SLVA_LOCK_MASK) == 0U)
            {
                switchStatus = kStatus_Timeout;
            }
            controller->SMPR = 0x04000000U;
        }
        controller->SPTRCLR &= ~XSPI_SPTRCLR_PREFETCH_DIS_MASK;
        controller->MCR &= ~XSPI_MCR_MDIS_MASK;
        if (livePsram)
        {
            controller->MCR |= XSPI_MCR_SWRSTSD_MASK;
            controller->MCR &= ~XSPI_MCR_SWRSTSD_MASK;
        }
        __DSB();
        __ISB();
    }
    CMPT__LLC->CCUCTCR = savedLlcControl;
    __DSB();
    __ISB();
    if (iCacheWasEnabled)
    {
        SCB_EnableICache();
    }
    if (dCacheWasEnabled)
    {
        SCB_EnableDCache();
    }
    return switchStatus;
}


#if defined(__ARMCC_VERSION)
__attribute__((section("InRoot$$Sections"), __noinline__))
#elif defined(__GNUC__)
__attribute__((used, section(".text.startup")))
#elif defined(__ICCARM__)
__attribute__((section(".text.startup")))
#endif
void BOARD_EarlyConfigMisc(void)
{
    /* Enable TCM (bank 0) via SYSCON POWERCON. GPR_COLD[0] bit 0 is the
     * cold-reset-latched TCM enable strap read by the SoC power/reset logic;
     * set it before any code needs TCM behind the CPU. */
    SYSCON__POWERCON_SOC_CTRL->GPR_COLD[0] |= 1U;

    // Enable I cache to speed up startup
    __DSB();
    __ISB();
    SCB->ICIALLU = 0U;
    __DSB();
    __ISB();
    SCB->CCR |= SCB_CCR_IC_Msk;
    __DSB();
    __ISB();
}

#if defined(__ARMCC_VERSION)
__attribute__((section("InRoot$$Sections"), __noinline__))
#elif defined(__GNUC__)
__attribute__((used, section(".text.startup")))
#elif defined(__ICCARM__)
__attribute__((section(".text.startup")))
#endif
void BOARD_EarlyConfigLLC(void)
{
    LLC_Type *llc = CMPT__LLC;

#if defined(BOARD_DEFER_LLC_PARTIAL_WRITE_ALLOC) && BOARD_DEFER_LLC_PARTIAL_WRITE_ALLOC
    /* Large PSRAM BSS clears can stall with partial-write allocation before CRT completes. */
    llc->CCUCAOR &= ~LLC_CCUCAOR_WRALLOCPARTIALEN_MASK;
    __DSB();
#endif

    /* Skip if LLC is already up (LOOKUPEN or FILLEN already set). ROM /
     * BootROM / prior boot stage may have initialized LLC; re-running the
     * init sequence on a live LLC risks disturbing valid tags in-flight. */
    if ((llc->CCUCTCR & (LLC_CCUCTCR_LOOKUPEN_MASK | LLC_CCUCTCR_FILLEN_MASK)) != 0U) {
        return;
    }

    /* Step 1: "Initialize valid entries" on Tag Array (ARRAYID=0, MNTOP=0).
     *   1a. Select Tag Array (ARRAYID=0 in CCUCMCR).
     *   1b. Ensure every way is enabled in CCUCMWVR. The default is 0xFF
     *       (all 8 ways) per RM 22.7.17, but writing it explicitly is
     *       REQUIRED -- empirically the tag invalidate misses ways unless
     *       CCUCMWVR is written first, even though its value doesn't
     *       change. Without this write, LLC returns 0 on cached Flash reads. */
    llc->CCUCMWVR = 0xFFU;
    /*   1c. Initiate the op (MNTOP=0 = Initialize valid entries).
     *   1d. Poll until CCUCMAR[MNTOPACTV] clears. */
    llc->CCUCMCR = LLC_CCUCMCR_ARRAYID(0U) | LLC_CCUCMCR_MNTOP(0U);
    while ((llc->CCUCMAR & LLC_CCUCMAR_MNTOPACTV_MASK) != 0U) { }

    /* Step 2: "Initialize all entries" on Data Array (ARRAYID=1, MNTOP=0).
     * Data-array init ignores CCUCMWVR and clears all ways. */
    llc->CCUCMCR = LLC_CCUCMCR_ARRAYID(1U) | LLC_CCUCMCR_MNTOP(0U);
    while ((llc->CCUCMAR & LLC_CCUCMAR_MNTOPACTV_MASK) != 0U) { }

    /* Step 3: Skip (no scratchpad).
     * Step 4: Enable LLC lookups. */
    llc->CCUCTCR = LLC_CCUCTCR_LOOKUPEN(1U);
    /* Step 5: Enable LLC fills. */
    llc->CCUCTCR = LLC_CCUCTCR_LOOKUPEN(1U) | LLC_CCUCTCR_FILLEN(1U);

    /* Step 6: Enable LLC error detection (both bits per RM). */
    llc->CCUUEDR = LLC_CCUUEDR_PROTERRDETEN(1U) | LLC_CCUUEDR_MEMERRDETEN(1U);

    /* Step 7: Enable LLC partial write allocation. */
#if !defined(BOARD_DEFER_LLC_PARTIAL_WRITE_ALLOC) || !BOARD_DEFER_LLC_PARTIAL_WRITE_ALLOC
    llc->CCUCAOR = LLC_CCUCAOR_WRALLOCPARTIALEN(1U);
#endif
}

/*
 * Invoked from SystemInit before SystemInitHook. Overrides the weak
 * default in devices/RT/RT2660/MIMXRT266x/system_MIMXRT266x.c. */
#if defined(__ARMCC_VERSION)
__attribute__((section("InRoot$$Sections"), __noinline__))
#elif defined(__GNUC__)
__attribute__((used, section(".text.startup")))
#elif defined(__ICCARM__)
__attribute__((section(".text.startup")))
#endif
void BOARD_EarlyInit(void)
{
    BOARD_EarlyConfigMisc();
    BOARD_EarlyConfigLLC();
}

/* Initialize debug console. */
void BOARD_InitDebugConsole(void)
{
    DbgConsole_Init(BOARD_DEBUG_UART_INSTANCE, BOARD_DEBUG_UART_BAUDRATE, BOARD_DEBUG_UART_TYPE, BOARD_DEBUG_UART_CLK_FREQ);
}

void BOARD_RequestTRDC(void)
{
    S3MU_Type *const mu = MAIN__SENTMU0_SENTMUA;
    uint32_t response[RELEASE_RDC_SIZE];

    /* Send Release-RDC message. Wait for TSR[i]=1 (TR[i] empty) before each
     * write. Payload codes come from board.h. */
    while ((mu->TSR & S3MU_TSR_TEn(1U << 0)) == 0U) { }
    mu->TR[0] = RELEASE_RDC;
    while ((mu->TSR & S3MU_TSR_TEn(1U << 1)) == 0U) { }
    mu->TR[1] = ((uint32_t)ALL_RDC << SHIFT_8) | 0x1U;

    /* Wait for RSR[i]=1 (RR[i] full) and drain the ELE response. */
    while ((mu->RSR & S3MU_RSR_RFn(1U << 0)) == 0U) { }
    response[0] = mu->RR[0];
    while ((mu->RSR & S3MU_RSR_RFn(1U << 1)) == 0U) { }
    response[1] = mu->RR[1];

    /* Verify the ELE accepted the request. A rejection here means the RDC
     * cannot be released and downstream masters would fault on access --
     * trap so the failure is visible on the debugger. */
    if ((response[0] != RELEASE_RDC_RESPONSE_HDR) ||
        ((response[1] != RESPONSE_SUCCESS) && (response[1] != RESPONSE_ALREADY_GRANTED)))
    {
        while (1) { __NOP(); }
    }
}

void BOARD_ConfigTRDC(void)
{
    BOARD_RequestTRDC();

#if defined(BOARD_TRDC_ALL_MASTER_TO_PREVELEGE_DOMAIN) && (BOARD_TRDC_ALL_MASTER_TO_PREVELEGE_DOMAIN == 1)
    /* Exhaustive: assign every TRDC master (MAIN / CMPT / WAKE / AUDIO /
     * COMM / MEDIA) to domain 0 so all initiator transfers see the same
     * access-control view as the CPU. Upper bounds are the last enumerator
     * in each block of trdc_master_t (fsl_trdc_soc.h); ranges are contiguous. */
    for (uint32_t i = 0U; i <= (uint32_t)kTRDC_MAIN_MasterTESTPORT; i++)
    {
        /* Skip reserved MAIN master slots (24, 25, 28, 29, 31). */
        if (i == (uint32_t)kTRDC_MAIN_MasterReserved0 ||
            i == (uint32_t)kTRDC_MAIN_MasterReserved1 ||
            i == (uint32_t)kTRDC_MAIN_MasterReserved2 ||
            i == (uint32_t)kTRDC_MAIN_MasterReserved3 ||
            i == (uint32_t)kTRDC_MAIN_MasterReserved4)
        {
            continue;
        }
        MAIN__TRDC_MGR->MDA_DFMT1[i].MDA_W_DFMT1[0] =
            TRDC_MDA_W_DFMT1_DID(0) | TRDC_MDA_W_DFMT1_VLD_MASK;
    }
    /* Skip kTRDC_CMPT_MasterCPU0_AXIM (0), kTRDC_CMPT_MasterCPU0_AHBP (1)
     * (already in DID 0) and kTRDC_CMPT_MasterReserved0/1 (2, 3). */
    for (uint32_t i = (uint32_t)kTRDC_CMPT_MasterLLC_RD;
         i <= (uint32_t)kTRDC_CMPT_MasterNPU; i++)
    {
        CMPT__TRDC_MGR->MDA_DFMT1[i].MDA_W_DFMT1[0] =
            TRDC_MDA_W_DFMT1_DID(0) | TRDC_MDA_W_DFMT1_VLD_MASK;
    }
    for (uint32_t i = 0U; i <= (uint32_t)kTRDC_WAKE_MasterWEDMA3Ch0_4; i++)
    {
        WAKE__TRDC_MGR->MDA_DFMT1[i].MDA_W_DFMT1[0] =
            TRDC_MDA_W_DFMT1_DID(0) | TRDC_MDA_W_DFMT1_VLD_MASK;
    }
    for (uint32_t i = 0U; i <= (uint32_t)kTRDC_AUDIO_MasterAEDMA3Ch0_4; i++)
    {
        AUDIO__TRDC_MGR->MDA_DFMT1[i].MDA_W_DFMT1[0] =
            TRDC_MDA_W_DFMT1_DID(0) | TRDC_MDA_W_DFMT1_VLD_MASK;
    }
    for (uint32_t i = 0U; i <= (uint32_t)kTRDC_COMM_MasterXSPI_RESP; i++)
    {
        COMM__TRDC_MGR->MDA_DFMT1[i].MDA_W_DFMT1[0] =
            TRDC_MDA_W_DFMT1_DID(0) | TRDC_MDA_W_DFMT1_VLD_MASK;
    }
    for (uint32_t i = 0U; i <= (uint32_t)kTRDC_MEDIA_MasterJPEG; i++)
    {
        MEDIA__TRDC_MGR->MDA_DFMT1[i].MDA_W_DFMT1[0] =
            TRDC_MDA_W_DFMT1_DID(0) | TRDC_MDA_W_DFMT1_VLD_MASK;
    }
#else
    /* CM85 bus ports: explicitly place both in domain 0 (processor
     * masters use the DFMT0 word layout: VLD | DID=0). */
    //CMPT__TRDC_MGR->MDA_DFMT1[kTRDC_CMPT_MasterCPU0_AXIM].MDA_W_DFMT1[0] =
    //    TRDC_MDA_W_DFMT0_VLD_MASK;
    //CMPT__TRDC_MGR->MDA_DFMT1[kTRDC_CMPT_MasterCPU0_AHBP].MDA_W_DFMT1[0] =
    //    TRDC_MDA_W_DFMT0_VLD_MASK;

    /* Assign MAIN non-processor masters to domain 0 so EDMA5 / MEDMA3
     * initiator transfers see the same access-control view as the CPU. */
    MAIN__TRDC_MGR->MDA_DFMT1[kTRDC_MAIN_MasterEDMA5Ch0_1].MDA_W_DFMT1[0]  =
        TRDC_MDA_W_DFMT1_DID(0) | TRDC_MDA_W_DFMT1_VLD_MASK;
    MAIN__TRDC_MGR->MDA_DFMT1[kTRDC_MAIN_MasterMEDMA3Ch0_1].MDA_W_DFMT1[0] =
        TRDC_MDA_W_DFMT1_DID(0) | TRDC_MDA_W_DFMT1_VLD_MASK;

    COMM__TRDC_MGR->MDA_DFMT1[kTRDC_COMM_MasterUSB0].MDA_W_DFMT1[0] =
        TRDC_MDA_W_DFMT1_DID(0) | TRDC_MDA_W_DFMT1_VLD_MASK;
    COMM__TRDC_MGR->MDA_DFMT1[kTRDC_COMM_MasterUSB1].MDA_W_DFMT1[0] =
        TRDC_MDA_W_DFMT1_DID(0) | TRDC_MDA_W_DFMT1_VLD_MASK;

    COMM__TRDC_MGR->MDA_DFMT1[kTRDC_COMM_MasterSDHC0].MDA_W_DFMT1[0] =
        TRDC_MDA_W_DFMT1_DID(0) | TRDC_MDA_W_DFMT1_VLD_MASK;
#endif
}

/* Disable cache and MPU and clear all MPU regions which is needed before whole MPU reconfiguration. */
void BOARD_ResetMPU(void)
{
    uint32_t i;
    uint32_t region_count = (MPU->TYPE & MPU_TYPE_DREGION_Msk) >> MPU_TYPE_DREGION_Pos;

    /* Disable branch predictor before invalidating the memory map; stale predictions
     * captured under the old MPU regions must not be used once regions change. The
     * caller is responsible for re-enabling SCB_CCR_BP_Msk after the new MPU layout
     * has been installed. */
    SCB->CCR &= ~SCB_CCR_BP_Msk;

    /* Disable I-cache and D-cache. CMSIS wrappers are idempotent so
     * unconditional calls are safe. */
#if defined(__ICACHE_PRESENT) && __ICACHE_PRESENT
    SCB_DisableICache();
#endif
#if defined(__DCACHE_PRESENT) && __DCACHE_PRESENT
    SCB_DisableDCache();
#endif

    /* Disable MPU */
    ARM_MPU_Disable();

    for (i = 0; i < region_count; i++)
    {
        ARM_MPU_ClrRegion(i);
    }
}

/* MPU + cache configuration.
 * Examples needing a different layout call BOARD_ResetMPU() first. */
void BOARD_ConfigMPU(void)
{
    uint32_t ncache_start;
    uint32_t ncache_size;
    uint32_t ncache_end;

#if defined(__CC_ARM) || defined(__ARMCC_VERSION)
    extern uint32_t Image$$RW_m_ncache$$Base[];
    extern uint32_t Image$$RW_m_ncache_aux$$Base[];
    ncache_start = (uint32_t)Image$$RW_m_ncache$$Base;
    ncache_size  = (uint32_t)Image$$RW_m_ncache_aux$$Base - ncache_start;
#elif defined(__ICCARM__) || defined(__GNUC__)
    extern uint32_t __NCACHE_REGION_START[];
    extern uint32_t __NCACHE_REGION_SIZE[];
    ncache_start = (uint32_t)__NCACHE_REGION_START;
    ncache_size  = (uint32_t)__NCACHE_REGION_SIZE;
#else
    #error "Unsupported toolchain: need __NCACHE_REGION_START / __NCACHE_REGION_SIZE"
#endif
    ncache_end = ncache_start + ncache_size - 1U;

    /* Disable branch predictor and caches, then disable MPU while remapping.
     * CMSIS SCB_Disable{I,D}Cache() are idempotent so unconditional calls
     * are safe whether or not the caches were already off. */
    SCB->CCR &= ~SCB_CCR_BP_Msk;
#if defined(__ICACHE_PRESENT) && __ICACHE_PRESENT
    SCB_DisableICache();
#endif
#if defined(__DCACHE_PRESENT) && __DCACHE_PRESENT
    SCB_DisableDCache();
#endif
    ARM_MPU_Disable();

    /* -- Memory attribute indices -- */
    uint32_t attr_outer_wb = ARM_MPU_ATTR_MEMORY_(0U, 1U, 1U, 1U);
#if defined(CACHE_MODE_WRITE_THROUGH)
    uint32_t attr_inner_cacheable = ARM_MPU_ATTR_MEMORY_(0U, 0U, 1U, 0U);
#else
    uint32_t attr_inner_cacheable = ARM_MPU_ATTR_MEMORY_(0U, 1U, 1U, 1U);
#endif

    ARM_MPU_SetMemAttr(0U, ARM_MPU_ATTR(ARM_MPU_ATTR_DEVICE, ARM_MPU_ATTR_DEVICE_nGnRnE));
    ARM_MPU_SetMemAttr(1U, ARM_MPU_ATTR(ARM_MPU_ATTR_NON_CACHEABLE, ARM_MPU_ATTR_NON_CACHEABLE));
    ARM_MPU_SetMemAttr(2U, ARM_MPU_ATTR(attr_outer_wb, attr_inner_cacheable));
    ARM_MPU_SetMemAttr(3U, ARM_MPU_ATTR(attr_outer_wb, ARM_MPU_ATTR_NON_CACHEABLE));

    /* -- Regions -- */
    /* ARM_MPU_RBAR(BASE, SH, RO, NP, XN)  --  RO=1 read-only, NP=1 allow-unpriv, XN=1 no-exec */
    /* ARM_MPU_RLAR(LIMIT, ATTR_IDX) */

    /* R0: Peripheral (AIPS) -- Device, XN. */
    ARM_MPU_SetRegion(0U,
        ARM_MPU_RBAR(0x40000000UL, ARM_MPU_SH_NON, 0U, 1U, 1U),
        ARM_MPU_RLAR(0x5FFFFFFFUL, 0U));

    /* R1: ITCM -- 256K, non-cacheable RW+exec. */
    ARM_MPU_SetRegion(1U,
        ARM_MPU_RBAR(0x00000000UL, ARM_MPU_SH_NON, 0U, 1U, 0U),
        ARM_MPU_RLAR(0x0003FFFFUL, 1U));

    /* R2: DTCM -- 256K, non-cacheable RW, XN. */
    ARM_MPU_SetRegion(2U,
        ARM_MPU_RBAR(0x20000000UL, ARM_MPU_SH_NON, 0U, 1U, 1U),
        ARM_MPU_RLAR(0x2003FFFFUL, 1U));

    /* R3: XSPI0 flash direct (LLC-bypass) window -- 64M, cacheable RO+exec.
     * Currently the active execution path (Flash base = 0x6000_0000). */
    ARM_MPU_SetRegion(3U,
        ARM_MPU_RBAR(0x60000000UL, ARM_MPU_SH_NON, 1U, 1U, 0U),
        ARM_MPU_RLAR(0x63FFFFFFUL, 2U));

    /* R4: XSPI0 flash LLC-cached window -- 64M, cacheable RO+exec.
     * Currently dead (same physical Flash cells as R3); kept for
     * defensive coverage in case future code reaches via this path. */
    ARM_MPU_SetRegion(4U,
        ARM_MPU_RBAR(0x68000000UL, ARM_MPU_SH_NON, 1U, 1U, 0U),
        ARM_MPU_RLAR(0x6BFFFFFFUL, 2U));

    if (ncache_start < 0x80000000UL)
    {
        /* NCACHE lives in SRAM2 tail (ram / xspi_nor targets). */

        /* R5: SRAM cacheable -- SRAM0+SRAM1+SRAM2 head, RW+exec. */
        ARM_MPU_SetRegion(5U,
            ARM_MPU_RBAR(0x22000000UL, ARM_MPU_SH_NON, 0U, 1U, 0U),
            ARM_MPU_RLAR(ncache_start - 1U, 2U));

        /* R6: SRAM NCACHE -- non-cacheable RW, XN. */
        ARM_MPU_SetRegion(6U,
            ARM_MPU_RBAR(ncache_start, ARM_MPU_SH_NON, 0U, 1U, 1U),
            ARM_MPU_RLAR(ncache_end, 1U));

        /* PSRAM may still be used here (e.g. a heap placed in PSRAM by an
         * xspi_nor_psram build whose NCACHE stays in SRAM). Map the populated
         * PSRAM explicitly on both XSPI1 paths; without these regions the
         * window falls back to the default map (Normal, cacheable) and is only
         * bounded by the Device/XN holes below. */

        /* R7: PSRAM direct path (0x80M, LLC-bypass) -- Attr2 cacheable, RW+exec. */
        ARM_MPU_SetRegion(7U,
            ARM_MPU_RBAR(0x80000000UL, ARM_MPU_SH_NON, 0U, 1U, 0U),
            ARM_MPU_RLAR(0x80000000UL + BOARD_PSRAM_SIZE - 1U, 2U));

        /* R8: PSRAM LLC-cached path (0x88M) -- Attr2 cacheable, RW+exec. */
        ARM_MPU_SetRegion(8U,
            ARM_MPU_RBAR(0x88000000UL, ARM_MPU_SH_NON, 0U, 1U, 0U),
            ARM_MPU_RLAR(0x88000000UL + BOARD_PSRAM_SIZE - 1U, 2U));
    }
    else
    {
        /* NCACHE lives in PSRAM tail (psram / xspi_nor_psram / psram_txt).
         * SRAM2 is used entirely as heap so it is fully cacheable here.
         * 0x8000_0000 (direct, LLC-bypass) and 0x8800_0000 (LLC-cached) are
         * two independent HW paths -- NOT address aliases -- to the same 32
         * MB PSRAM cells. Linker symbols are 0x8800_0000-based; subtract
         * 0x0800_0000 to get the matching address on the direct path.
         * Applying the same cacheable / NCACHE split to both windows keeps
         * the physical byte's cache attribute consistent no matter which
         * path the CPU uses. */
        uint32_t ncache_start_direct = ncache_start - 0x08000000UL;
        uint32_t ncache_end_direct   = ncache_end   - 0x08000000UL;

        /* R5: SRAM cacheable -- all 768K (SRAM0+SRAM1+SRAM2), RW+exec. */
        ARM_MPU_SetRegion(5U,
            ARM_MPU_RBAR(0x22000000UL, ARM_MPU_SH_NON, 0U, 1U, 0U),
            ARM_MPU_RLAR(0x220BFFFFUL, 2U));

        /* R6: PSRAM direct path (0x80M, LLC-bypass) cacheable head
         * -- Attr2 inner WB / outer WB, RW+exec. */
        ARM_MPU_SetRegion(6U,
            ARM_MPU_RBAR(0x80000000UL, ARM_MPU_SH_NON, 0U, 1U, 0U),
            ARM_MPU_RLAR(ncache_start_direct - 1U, 2U));

        /* R7: PSRAM direct path NCACHE tail -- Attr3 inner NC / outer WB, RW, XN. */
        ARM_MPU_SetRegion(7U,
            ARM_MPU_RBAR(ncache_start_direct, ARM_MPU_SH_NON, 0U, 1U, 1U),
            ARM_MPU_RLAR(ncache_end_direct, 3U));

        /* R8: PSRAM LLC-cached path (0x88M) cacheable head
         * -- Attr2 inner WB / outer WB, RW+exec. */
        ARM_MPU_SetRegion(8U,
            ARM_MPU_RBAR(0x88000000UL, ARM_MPU_SH_NON, 0U, 1U, 0U),
            ARM_MPU_RLAR(ncache_start - 1U, 2U));

        /* R9: PSRAM LLC-cached path NCACHE tail -- Attr3 inner NC / outer WB, RW, XN. */
        ARM_MPU_SetRegion(9U,
            ARM_MPU_RBAR(ncache_start, ARM_MPU_SH_NON, 0U, 1U, 1U),
            ARM_MPU_RLAR(ncache_end, 3U));
    }

    /* R10/R11: unpopulated remainder of the two 128M XSPI1 windows -- Device,
     * XN. Under the default memory map these addresses are Normal memory, so
     * the CM85 may issue speculative reads to them (e.g. through a stale
     * pointer in a not-taken branch). On the 0x88M path such a read becomes an
     * LLC line fill beyond the end of the PSRAM, the XSPI returns an AXI read
     * error (CCUUESR UERRTYPE=3) and the LLC state is left corrupted, so later
     * accesses to valid PSRAM data take a precise BusFault. Device memory is
     * never accessed speculatively. */
    ARM_MPU_SetRegion(10U,
        ARM_MPU_RBAR(0x80000000UL + BOARD_PSRAM_SIZE, ARM_MPU_SH_NON, 0U, 1U, 1U),
        ARM_MPU_RLAR(0x87FFFFFFUL, 0U));
    ARM_MPU_SetRegion(11U,
        ARM_MPU_RBAR(0x88000000UL + BOARD_PSRAM_SIZE, ARM_MPU_SH_NON, 0U, 1U, 1U),
        ARM_MPU_RLAR(0x8FFFFFFFUL, 0U));

#if BOARD_CONFIG_NPU_MPU
    /* R12: NPU SRAM -- Device. */
    ARM_MPU_SetRegion(12U,
        ARM_MPU_RBAR(0x20900000UL, ARM_MPU_SH_NON, 0U, 0U, 0U),
        ARM_MPU_RLAR(0x20900FFFUL, 0U));
#endif

    /*
     * Enable MPU with PRIVDEFENA + HFNMIENA:
     *   PRIVDEFENA — privileged access to unmapped ranges falls back to the
     *                default memory map. Required for Cortex-M85 SCS at
     *                0xE000_0000+ and other system-space accesses.
     *   HFNMIENA   — MPU stays active during HardFault / NMI / FAULTMASK
     *                handlers (otherwise memory would be unprotected there).
     */
    ARM_MPU_Enable(MPU_CTRL_PRIVDEFENA_Msk | MPU_CTRL_HFNMIENA_Msk);

    /* Re-enable branch predictor and both caches now that the MPU map is
     * installed. */
    SCB->CCR |= SCB_CCR_BP_Msk;
    SCB_EnableICache();
    SCB_EnableDCache();
}

/* Common board settings: install the MPU map, apply the default power policy
 * (domain/active-clock-source baseline; low-power gating baseline), bring up the
 * boot clocks, release TRDC ownership from ELE and assign non-CPU masters to
 * domain 0, then mux the debug UART pins and bring up the debug console.
 * Called from BOARD_InitHardware() before user code. Examples that own the
 * debug UART peripheral (LPUART driver examples) or use a non-UART debug
 * console (hello_world_virtual_com over USB CDC) must not call this and
 * should instead inline BOARD_ConfigMPU / BOARD_InitBootClocks / BOARD_ConfigTRDC
 * plus their own console setup. */
void BOARD_CommonSetting(void)
{
#if defined(BOARD_USE_PF9453) && BOARD_USE_PF9453
    /* MUST run before POWER_Init()/BOARD_InitBootClocks() ramps the core to HP - VDD_CORE
     * must already be at its HP set point when that ramp happens. */
    BOARD_InitPmicSupply();
#endif
    BOARD_ConfigMPU();
    POWER_Init();
    BOARD_ConfigTRDC();
    BOARD_InitBootClocks();
    BOARD_InitDEBUG_UARTPins();
    BOARD_InitDebugConsole();
    BOARD_CreateGpioHandle();
}

#if defined(SDK_I2C_BASED_COMPONENT_USED) && SDK_I2C_BASED_COMPONENT_USED
void BOARD_LPI2C_Init(LPI2C_Type *base, uint32_t clkSrc_Hz)
{
    lpi2c_master_config_t lpi2cConfig = {0};

    /*
     * lpi2cConfig.debugEnable = false;
     * lpi2cConfig.ignoreAck = false;
     * lpi2cConfig.pinConfig = kLPI2C_2PinOpenDrain;
     * lpi2cConfig.baudRate_Hz = 100000U;
     * lpi2cConfig.busIdleTimeout_ns = 0;
     * lpi2cConfig.pinLowTimeout_ns = 0;
     * lpi2cConfig.sdaGlitchFilterWidth_ns = 0;
     * lpi2cConfig.sclGlitchFilterWidth_ns = 0;
     */
    LPI2C_MasterGetDefaultConfig(&lpi2cConfig);
    lpi2cConfig.debugEnable = true;
    LPI2C_MasterInit(base, &lpi2cConfig, clkSrc_Hz);
}

status_t BOARD_LPI2C_Send(LPI2C_Type *base,
                          uint8_t deviceAddress,
                          uint32_t subAddress,
                          uint8_t subAddressSize,
                          uint8_t *txBuff,
                          uint8_t txBuffSize)
{
    lpi2c_master_transfer_t xfer;

    xfer.flags          = kLPI2C_TransferDefaultFlag;
    xfer.slaveAddress   = deviceAddress;
    xfer.direction      = kLPI2C_Write;
    xfer.subaddress     = subAddress;
    xfer.subaddressSize = subAddressSize;
    xfer.data           = txBuff;
    xfer.dataSize       = txBuffSize;

    return LPI2C_MasterTransferBlocking(base, &xfer);
}

status_t BOARD_LPI2C_Receive(LPI2C_Type *base,
                             uint8_t deviceAddress,
                             uint32_t subAddress,
                             uint8_t subAddressSize,
                             uint8_t *rxBuff,
                             uint8_t rxBuffSize)
{
    lpi2c_master_transfer_t xfer;

    xfer.flags          = kLPI2C_TransferDefaultFlag;
    xfer.slaveAddress   = deviceAddress;
    xfer.direction      = kLPI2C_Read;
    xfer.subaddress     = subAddress;
    xfer.subaddressSize = subAddressSize;
    xfer.data           = rxBuff;
    xfer.dataSize       = rxBuffSize;

    return LPI2C_MasterTransferBlocking(base, &xfer);
}

status_t BOARD_LPI2C_SendSCCB(LPI2C_Type *base,
                              uint8_t deviceAddress,
                              uint32_t subAddress,
                              uint8_t subAddressSize,
                              uint8_t *txBuff,
                              uint8_t txBuffSize)
{
    lpi2c_master_transfer_t xfer;

    xfer.flags          = kLPI2C_TransferDefaultFlag;
    xfer.slaveAddress   = deviceAddress;
    xfer.direction      = kLPI2C_Write;
    xfer.subaddress     = subAddress;
    xfer.subaddressSize = subAddressSize;
    xfer.data           = txBuff;
    xfer.dataSize       = txBuffSize;

    return LPI2C_MasterTransferBlocking(base, &xfer);
}

status_t BOARD_LPI2C_ReceiveSCCB(LPI2C_Type *base,
                                 uint8_t deviceAddress,
                                 uint32_t subAddress,
                                 uint8_t subAddressSize,
                                 uint8_t *rxBuff,
                                 uint8_t rxBuffSize)
{
    status_t status;
    lpi2c_master_transfer_t xfer;

    xfer.flags          = kLPI2C_TransferDefaultFlag;
    xfer.slaveAddress   = deviceAddress;
    xfer.direction      = kLPI2C_Write;
    xfer.subaddress     = subAddress;
    xfer.subaddressSize = subAddressSize;
    xfer.data           = NULL;
    xfer.dataSize       = 0;

    status = LPI2C_MasterTransferBlocking(base, &xfer);

    if (kStatus_Success == status)
    {
        xfer.subaddressSize = 0;
        xfer.direction      = kLPI2C_Read;
        xfer.data           = rxBuff;
        xfer.dataSize       = rxBuffSize;

        status = LPI2C_MasterTransferBlocking(base, &xfer);
    }

    return status;
}

void BOARD_Camera_I2C_Init(void)
{
    CLOCK_EnableClock(kCLOCK_MAIN_hsp_lpi2c0);
    BOARD_LPI2C_Init(BOARD_CAMERA_I2C_BASEADDR, BOARD_CAMERA_I2C_CLOCK_FREQ);
}

status_t BOARD_Camera_I2C_SendSCCB(
    uint8_t deviceAddress, uint32_t subAddress, uint8_t subAddressSize, const uint8_t *txBuff, uint8_t txBuffSize)
{
    return BOARD_LPI2C_SendSCCB(BOARD_CAMERA_I2C_BASEADDR, deviceAddress, subAddress, subAddressSize, (uint8_t *)txBuff,
                                txBuffSize);
}

status_t BOARD_Camera_I2C_ReceiveSCCB(
    uint8_t deviceAddress, uint32_t subAddress, uint8_t subAddressSize, uint8_t *rxBuff, uint8_t rxBuffSize)
{
    return BOARD_LPI2C_ReceiveSCCB(BOARD_CAMERA_I2C_BASEADDR, deviceAddress, subAddress, subAddressSize, rxBuff,
                                   rxBuffSize);
}

#if defined(BOARD_TOUCH_I2C_BASEADDR)
void BOARD_PanelTouch_I2C_Init(void)
{
    CLOCK_EnableClock(BOARD_TOUCH_I2C_CLOCK);
    BOARD_LPI2C_Init(BOARD_TOUCH_I2C_BASEADDR, BOARD_TOUCH_I2C_CLOCK_FREQ);
}

status_t BOARD_PanelTouch_I2C_Send(
    uint8_t deviceAddress, uint32_t subAddress, uint8_t subAddressSize, const uint8_t *txBuff, uint8_t txBuffSize)
{
    return BOARD_LPI2C_Send(BOARD_TOUCH_I2C_BASEADDR, deviceAddress, subAddress, subAddressSize,
                          (uint8_t *)txBuff, txBuffSize);
}

status_t BOARD_PanelTouch_I2C_Receive(
    uint8_t deviceAddress, uint32_t subAddress, uint8_t subAddressSize, uint8_t *rxBuff, uint8_t rxBuffSize)
{
    return BOARD_LPI2C_Receive(BOARD_TOUCH_I2C_BASEADDR, deviceAddress, subAddress, subAddressSize, rxBuff,
                             rxBuffSize);
}
#endif /* BOARD_TOUCH_I2C_BASEADDR */

status_t BOARD_I2C_DeviceSend(void *base,
                               uint8_t deviceAddress,
                               uint32_t subAddress,
                               uint8_t subAddressSize,
                               const uint8_t *txBuff,
                               uint8_t txBuffSize,
                               uint32_t flags)
{
    return BOARD_LPI2C_Send((LPI2C_Type *)base, deviceAddress, subAddress, subAddressSize, (uint8_t *)txBuff,
                            txBuffSize);
}

status_t BOARD_I2C_DeviceReceive(void *base,
                                  uint8_t deviceAddress,
                                  uint32_t subAddress,
                                  uint8_t subAddressSize,
                                  uint8_t *rxBuff,
                                  uint8_t rxBuffSize,
                                  uint32_t flags)
{
    return BOARD_LPI2C_Receive((LPI2C_Type *)base, deviceAddress, subAddress, subAddressSize, rxBuff, rxBuffSize);
}
#endif


#if defined(BOARD_USE_PCAL6524) && BOARD_USE_PCAL6524
/* Board-level singleton: drivers/examples that don't manage their own handle
 * use BOARD_GetPCAL6524Handle(). ENET examples that pass their own handle to
 * BOARD_InitPCAL6524(handle) bypass this singleton. */
static pcal6524_handle_t s_pcal6524Handle;
static bool s_pcal6524Initialized = false;

/* IRQ-masking lock installed on every PCAL6524 handle initialized through
 * board.c. The PCAL6524 driver wraps every R-M-W (and its InterruptHandler
 * snapshot) with this hook so the MCU GPIO ISR for the PCAL6524 INT line
 * (see BOARD_PCAL6524_INT_IRQ_HANDLER below) cannot race task-context I/O on
 * prevPinStates. Masking the INT IRQ is sufficient — the LPI2C transport
 * itself is blocking-polling (BOARD_LPI2C_Send/Receive) so no other shared
 * resource is at risk. Safe to call before the IRQ has been enabled in NVIC:
 * DisableIRQ/EnableIRQ just twiddle NVIC enable bits and have no effect on
 * pending pin state. */
static status_t BOARD_PCAL6524_Lock(bool lock)
{
    if (lock)
    {
        DisableIRQ(BOARD_PCAL6524_INT_IRQ);
    }
    else
    {
        EnableIRQ(BOARD_PCAL6524_INT_IRQ);
    }
    return kStatus_Success;
}

void BOARD_PCAL6524_I2C_Init(void)
{
    BOARD_LPI2C_Init(BOARD_PCAL6524_I2C, BOARD_PCAL6524_I2C_CLOCK_FREQ);
    BOARD_Init6524Pins();
}

void BOARD_InitPCAL6524(pcal6524_handle_t *handle)
{
    BOARD_PCAL6524_I2C_Init();

    static const pcal6524_config_t config = {
        .i2cBase         = BOARD_PCAL6524_I2C,
        .i2cAddr         = BOARD_PCAL6524_I2C_ADDR,
        .I2C_SendFunc    = BOARD_I2C_DeviceSend,
        .I2C_ReceiveFunc = BOARD_I2C_DeviceReceive,
    };

    PCAL6524_Init(handle, &config);

    /* PCAL6524 takes its lock hook on the handle (not the config). NULL after
     * Init; install our IRQ-masking lock so callers that don't care can ignore
     * the hook entirely. Existing ENET examples that pass their own handle
     * get the same lock — harmless: they never EnableIRQ(BOARD_PCAL6524_INT_IRQ),
     * so the DisableIRQ/EnableIRQ inside the lock are no-ops on their flow. */
    handle->lock = BOARD_PCAL6524_Lock;
}

pcal6524_handle_t *BOARD_GetPCAL6524Handle(void)
{
    if (!s_pcal6524Initialized)
    {
        BOARD_InitPCAL6524(&s_pcal6524Handle);
        s_pcal6524Initialized = true;
    }
    return &s_pcal6524Handle;
}

static void BOARD_PCAL6524_GpioCallback(GPIO_Type *base, gpio_handle_t *handle, uint32_t pinMask, void *userData)
{
    (void)base;
    (void)handle;
    (void)pinMask;
    (void)userData;
    (void)PCAL6524_InterruptHandler(&s_pcal6524Handle);
}

void BOARD_EnablePCAL6524Interrupt(void)
{
    /* PCAL6524 INT is active-LOW open-drain → falling edge on the MCU side.
     * The INT pad mux (BOARD_Init6524Pins in pin_mux.c) must be invoked from
     * the example's BOARD_InitHardware before this point. */
    const gpio_pin_config_t intPinConfig = {
        .pinDirection = kGPIO_DigitalInput,
        .outputLogic  = 0U,
    };
    GPIO_PinInit(BOARD_PCAL6524_INT_GPIO, BOARD_PCAL6524_INT_PIN, &intPinConfig);
    GPIO_SetPinInterruptConfig(BOARD_PCAL6524_INT_GPIO, BOARD_PCAL6524_INT_PIN,
                               kGPIO_InterruptFallingEdge);
    GPIO_GpioClearInterruptFlags(BOARD_PCAL6524_INT_GPIO, 1U << BOARD_PCAL6524_INT_PIN);
    (void)GPIO_SetPinCallback(&g_gpio0Handle, 1U << BOARD_PCAL6524_INT_PIN, BOARD_PCAL6524_GpioCallback, NULL);
}
#endif /* BOARD_USE_PCAL6524 */

#if defined(BOARD_USE_PCA9555) && BOARD_USE_PCA9555
/* Board-level singleton; same rationale as PCAL6524 above. */
static pca9555_handle_t s_pca9555Handle;
static bool s_pca9555Initialized = false;

/* IRQ-masking lock; same rationale as PCAL6524 above. */
static status_t BOARD_PCA9555_Lock(bool lock)
{
    if (lock)
    {
        DisableIRQ(BOARD_PCA9555_INT_IRQ);
    }
    else
    {
        EnableIRQ(BOARD_PCA9555_INT_IRQ);
    }
    return kStatus_Success;
}

void BOARD_PCA9555_I2C_Init(void)
{
    BOARD_LPI2C_Init(BOARD_PCA9555_I2C, BOARD_PCA9555_I2C_CLOCK_FREQ);
    BOARD_InitPCA9555Pins();
}

void BOARD_InitPCA9555(pca9555_handle_t *handle)
{
    pca9555_config_t config;

    BOARD_PCA9555_I2C_Init();

    config.i2cBase         = BOARD_PCA9555_I2C;
    config.i2cAddr         = BOARD_PCA9555_I2C_ADDR;
    config.I2C_SendFunc    = BOARD_I2C_DeviceSend;
    config.I2C_ReceiveFunc = BOARD_I2C_DeviceReceive;
    config.lockFunc        = BOARD_PCA9555_Lock;

    (void)PCA9555_Init(handle, &config);
}

pca9555_handle_t *BOARD_GetPCA9555Handle(void)
{
    if (!s_pca9555Initialized)
    {
        BOARD_InitPCA9555(&s_pca9555Handle);
        s_pca9555Initialized = true;
    }
    return &s_pca9555Handle;
}

static void BOARD_PCA9555_GpioCallback(GPIO_Type *base, gpio_handle_t *handle, uint32_t pinMask, void *userData)
{
    (void)base;
    (void)handle;
    (void)pinMask;
    (void)userData;
    (void)PCA9555_InterruptHandler(&s_pca9555Handle);
}

void BOARD_EnablePCA9555Interrupt(void)
{
    /* PCA9555 EXP_nIRQ2 is active-LOW open-drain → falling edge on the MCU side.
     * The INT pad mux (BOARD_InitPCA9555Pins in pin_mux.c — PIO3_29 →
     * HSP_GPIO1 pin 29) must be invoked from the example's BOARD_InitHardware
     * before this point. */
    const gpio_pin_config_t intPinConfig = {
        .pinDirection = kGPIO_DigitalInput,
        .outputLogic  = 0U,
    };
    GPIO_PinInit(BOARD_PCA9555_INT_GPIO, BOARD_PCA9555_INT_PIN, &intPinConfig);
    GPIO_SetPinInterruptConfig(BOARD_PCA9555_INT_GPIO, BOARD_PCA9555_INT_PIN,
                               kGPIO_InterruptFallingEdge);
    GPIO_GpioClearInterruptFlags(BOARD_PCA9555_INT_GPIO, 1U << BOARD_PCA9555_INT_PIN);
    (void)GPIO_SetPinCallback(&g_gpio1Handle, 1U << BOARD_PCA9555_INT_PIN, BOARD_PCA9555_GpioCallback, NULL);
}
#endif /* BOARD_USE_PCA9555 */

#if defined(BOARD_USE_PF9453) && BOARD_USE_PF9453
/* Board-level singleton, populated by BOARD_InitPmicSupply(). */
static pf9453_handle_t s_pf9453Handle;

/* PF9453 I2C transport wrappers. pf9453_handle_t's callback contract has no `base` parameter
 * (unlike PCAL6524/PCA9555's), so the generic BOARD_I2C_DeviceSend/Receive(void *base, ...)
 * wrappers above don't fit; these thin adapters close over BOARD_PF9453_LPI2C and forward to
 * the existing generic BOARD_LPI2C_Send/Receive(LPI2C_Type *base, ...). */
static status_t BOARD_Pf9453I2cSend(
    uint8_t deviceAddress, uint32_t subAddress, uint8_t subAddressSize, uint8_t *txBuff, uint8_t txBuffSize)
{
    return BOARD_LPI2C_Send(BOARD_PF9453_LPI2C, deviceAddress, subAddress, subAddressSize, txBuff, txBuffSize);
}

static status_t BOARD_Pf9453I2cReceive(
    uint8_t deviceAddress, uint32_t subAddress, uint8_t subAddressSize, uint8_t *rxBuff, uint8_t rxBuffSize)
{
    return BOARD_LPI2C_Receive(BOARD_PF9453_LPI2C, deviceAddress, subAddress, subAddressSize, rxBuff, rxBuffSize);
}

status_t BOARD_PmicSetCoreVoltage(uint8_t voutAdjCode)
{
    /* voutAdjCode is the RT2660 on-chip DCDC VOUT_ADJ code fsl_power would otherwise write
     * (POWER_PMUCFG_CORELEVEL_090V/_080V), not a millivolt value - PF9453_SetBuck2RunVoltage
     * cannot be assigned to power_ext_regulator_hooks_t::setCoreVoltage directly. */
    uint16_t millivolt = (voutAdjCode == POWER_PMUCFG_CORELEVEL_090V) ? 900U : 800U;
    return PF9453_SetBuck2RunVoltage(&s_pf9453Handle, millivolt);
}

/* power_ext_regulator_hooks_t::setStandbyTarget. Deep Sleep and Power Down both select the
 * PF9453 STANDBY profile (PF9453_SetStandbyTarget) - they are told apart by dynamically
 * rewriting BUCK2/BUCK3's enableMode via I2C, not by the profile. LDO1's ENMODE is also
 * explicitly re-written here (ON at ACTIVE/STANDBY for both modes) as a safety net against
 * the init-time PF9453_ConfigLdo1 failing silently (its return value is discarded). `*pmicModeCode`
 * is fixed at 1 ("standby request asserted", the only documented PMICCFG_STBY.PMIC_MODE value) */
static status_t BOARD_PmicSetStandbyTarget(power_low_power_mode_t mode, uint8_t *pmicModeCode)
{
    status_t status;

    switch (mode)
    {
        case kPOWER_DeepSleep:
            status = PF9453_SetStandbyTarget(&s_pf9453Handle, kPF9453_StandbySbyt);
            if (status == kStatus_Success)
            {
                status = PF9453_ModifyReg(&s_pf9453Handle, PF9453_BUCK2CTRL, PF9453_ENMODE_MASK,
                                          (uint8_t)kPF9453_EnableOnActiveStandby);
            }
            if (status == kStatus_Success)
            {
                status = PF9453_ModifyReg(&s_pf9453Handle, PF9453_BUCK3CTRL, PF9453_ENMODE_MASK,
                                          (uint8_t)kPF9453_EnableOnActiveStandby);
            }
            if (status == kStatus_Success)
            {
                /* L1_ENMODE = 10: ON at ACTIVE/STANDBY, OFF at DPSTANDBY.
                 * Written explicitly here because the init-time PF9453_ConfigLdo1 call may fail
                 * silently (return value discarded), leaving L1_ENMODE at its reset default of
                 * 01 (ON at RUN only) which would incorrectly disable LDO1 in STANDBY. */
                status = PF9453_ModifyReg(&s_pf9453Handle, PF9453_LDO1_CFG, PF9453_ENMODE_MASK,
                                          (uint8_t)kPF9453_EnableOnActiveStandby);
            }
            break;

        case kPOWER_PowerDown:
            /* Same PF9453 profile as Deep Sleep - BUCK2/BUCK3 are told apart from Deep Sleep by
             * the enableMode rewrite below, not by the profile selection. */
            status = PF9453_SetStandbyTarget(&s_pf9453Handle, kPF9453_StandbySbyt);
            if (status == kStatus_Success)
            {
                status = PF9453_ModifyReg(&s_pf9453Handle, PF9453_BUCK2CTRL, PF9453_ENMODE_MASK,
                                          (uint8_t)kPF9453_EnableOnActive);
            }
            if (status == kStatus_Success)
            {
                status = PF9453_ModifyReg(&s_pf9453Handle, PF9453_BUCK3CTRL, PF9453_ENMODE_MASK,
                                          (uint8_t)kPF9453_EnableOnActiveStandby);
            }
            if (status == kStatus_Success)
            {
                /* LDO1 stays ON in STANDBY mode - same setting as Deep Sleep. Written explicitly
                 * here as a safety net in case the init-time write was missed. */
                status = PF9453_ModifyReg(&s_pf9453Handle, PF9453_LDO1_CFG, PF9453_ENMODE_MASK,
                                          (uint8_t)kPF9453_EnableOnActiveStandby);
            }    
            break;

        case kPOWER_DeepPowerDown:
            /* DPSTANDBY turns BUCK2/BUCK3/LDO1 off regardless of their current enableMode, so no
             * enableMode rewrite is needed here. */
            status = PF9453_SetStandbyTarget(&s_pf9453Handle, kPF9453_StandbyDeepStby);
            break;

        default:
            status = kStatus_InvalidArgument;
            break;
    }

    if (status == kStatus_Success)
    {
        *pmicModeCode = 1U;
    }

    return status;
}

static const power_ext_regulator_hooks_t s_pf9453Hooks = {
    .setCoreVoltage    = BOARD_PmicSetCoreVoltage,
    .setStandbyTarget  = BOARD_PmicSetStandbyTarget,
};

void BOARD_InitPmicSupply(void)
{
    /* The LPI2C1 clock root must already be configured (BOARD_CommonSetting() calls this before
     * BOARD_InitBootClocks()). BOARD_LPI2C_Init asserts non-zero clock source internally. */
    BOARD_InitI2CPins();
    BOARD_LPI2C_Init(BOARD_PF9453_LPI2C, BOARD_PF9453_LPI2C_CLK_FREQ);

    pf9453_config_t pmicConfig;
    pmicConfig.I2C_SendFunc    = BOARD_Pf9453I2cSend;
    pmicConfig.I2C_ReceiveFunc = BOARD_Pf9453I2cReceive;
    pmicConfig.slaveAddress    = BOARD_PF9453_I2C_ADDR;
    PF9453_CreateHandle(&s_pf9453Handle, &pmicConfig);

    /* BUCK2 (VDD_CORE): one-shot bring-up matching the HP run set point so the boot-clock ramp
     * to HP has adequate VDD_CORE; enableMode is baseline here and gets rewritten by
     * BOARD_PmicSetStandbyTarget() at the first Deep Sleep or Power Down entry. */
    pf9453_buck2_config_t buck2Config;
    buck2Config.runMillivolt     = 900U;
    buck2Config.standbyMillivolt = 650U;
    buck2Config.enableMode       = kPF9453_EnableOnActiveStandby;
    buck2Config.forcePwm         = false;
    buck2Config.activeDischarge  = false;
    buck2Config.dvsRamp          = kPF9453_Buck2Ramp_25mVPer2us; /* reset default. */
    (void)PF9453_ConfigBuck2(&s_pf9453Handle, &buck2Config);

    /* BUCK3 (1.8V group: VDD_PMU/VDD_DCDC/VDD_1V8/VDDA_1V8/...): baseline enableMode is
     * overwritten at the first Deep Sleep or Power Down entry the same way BUCK2's is. */
    pf9453_buck_config_t buck3Config;
    buck3Config.millivolt       = 1800U;
    buck3Config.enableMode      = kPF9453_EnableOnActiveStandby;
    buck3Config.forcePwm        = false;
    buck3Config.activeDischarge = false;
    (void)PF9453_ConfigBuck3(&s_pf9453Handle, &buck3Config);

    /* LDO1 (VDD_0V8): baseline enableMode. BOARD_PmicSetStandbyTarget() explicitly re-writes
     * L1_ENMODE before each Deep Sleep / Power Down entry as a safety net - if this init
     * write fails silently (return value discarded), the hook write keeps LDO1 correctly on
     * in STANDBY mode. ON at ACTIVE/STANDBY; OFF at DPSTANDBY (per L1_ENMODE=10b). */
    pf9453_ldo_config_t ldo1Config;
    ldo1Config.millivolt       = 800U;
    ldo1Config.enableMode      = kPF9453_EnableOnActiveStandby;
    ldo1Config.activeDischarge = true;
    (void)PF9453_ConfigLdo1(&s_pf9453Handle, &ldo1Config);

    POWER_SetExtRegulatorHooks(&s_pf9453Hooks);
}
#endif /* BOARD_USE_PF9453 */
