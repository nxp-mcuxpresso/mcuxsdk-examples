/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "fsl_debug_console.h"
#include "board.h"
#include "app.h"
#include "fsl_tro.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/

#ifndef DEMO_TRO_REF_CLK_FREQ
#error "DEMO_TRO_REF_CLK_FREQ must be defined by the board app.h"
#endif

#ifndef DEMO_TRO_WINDOW_SIZE
#define DEMO_TRO_WINDOW_SIZE (2400U)
#endif

/*
 * Hz of tro_clk per snapshot count.
 *
 *   f_tro = snapshot * refClkFreq / windowSize
 *
 * Multiplying first overflows 32 bits: 14400 counts times 24 MHz is a 39-bit
 * value, and the DSC build has no usable 64-bit arithmetic. So
 * refClkFreq / windowSize is computed at build time, and only
 * snapshot * DEMO_TRO_HZ_PER_COUNT is left for run time.
 *
 * The division must be exact, otherwise the remainder causes a frequency error.
 */
#if (DEMO_TRO_REF_CLK_FREQ % DEMO_TRO_WINDOW_SIZE) != 0U
#error "DEMO_TRO_REF_CLK_FREQ must be a whole multiple of DEMO_TRO_WINDOW_SIZE"
#endif
#define DEMO_TRO_HZ_PER_COUNT (DEMO_TRO_REF_CLK_FREQ / DEMO_TRO_WINDOW_SIZE)

/*
 * Phase comparator integration interval, in windows, i.e.
 * N * DEMO_TRO_WINDOW_SIZE reference clock cycles.
 */
#ifndef DEMO_TRO_PHASE_WINDOWS
#define DEMO_TRO_PHASE_WINDOWS (1000UL)
#endif

/* Resolution of the phase measurement, in Hz: 1 / integration time. */
#define DEMO_TRO_PHASE_RESOLUTION_HZ (DEMO_TRO_HZ_PER_COUNT / DEMO_TRO_PHASE_WINDOWS)
#if (DEMO_TRO_HZ_PER_COUNT % DEMO_TRO_PHASE_WINDOWS) != 0U
#error "DEMO_TRO_HZ_PER_COUNT must be a whole multiple of DEMO_TRO_PHASE_WINDOWS"
#endif


/* Saturation limits of the 22-bit signed PHASE_CNT. */
#define DEMO_TRO_PHASE_SAT_POS (2097151L)
#define DEMO_TRO_PHASE_SAT_NEG (-2097152L)

/* Test case being run, selects what the ISR records. */
#define DEMO_CASE_NONE             (0U)
#define DEMO_CASE_GUARD_BAND_CHECK (1U)
#define DEMO_CASE_FREQ_MEASURE     (2U)
#define DEMO_CASE_PHASE_COMPARATOR (3U)

/*******************************************************************************
 * Prototypes
 ******************************************************************************/

/* Shared by the window expired, above WIN_MAX and below WIN_MIN interrupts. */
void TRO_IRQHANDLER(void);

static void DEMO_StartWindows(uint32_t maxThreshold, uint32_t minThreshold, uint32_t interruptMask);
static void DEMO_StopWindows(void);
static void DEMO_GuardBandCheck(void);
static uint32_t DEMO_FreqMeasure(void);
static void DEMO_PhaseComparator(uint32_t snapshot);

/*******************************************************************************
 * Variables
 ******************************************************************************/

static volatile uint8_t g_demoCaseID = DEMO_CASE_NONE;
static volatile uint32_t g_isrFlags;
static volatile uint32_t g_isrSnapshot;
static volatile uint32_t g_isrWindows;

/*******************************************************************************
 * Code
 ******************************************************************************/

#pragma interrupt alignsp saveall
void TRO_IRQHANDLER(void)
{
    uint32_t flags = TRO_GetInterruptStatusFlags(DEMO_TRO);

    if (DEMO_CASE_GUARD_BAND_CHECK == g_demoCaseID)
    {
        g_isrFlags |= flags;
    }
    else if (DEMO_CASE_FREQ_MEASURE == g_demoCaseID)
    {
        if (0U != (flags & (uint32_t)kTRO_WindowExpiredFlag))
        {
            g_isrSnapshot = TRO_GetWindowSnapshot(DEMO_TRO);
            g_isrFlags |= flags;
        }
    }
    else if (DEMO_CASE_PHASE_COMPARATOR == g_demoCaseID)
    {
        /* Time base of the integration. */
        if (0U != (flags & (uint32_t)kTRO_WindowExpiredFlag))
        {
            g_isrWindows++;
        }
    }
    else
    {
        /* No case running. */
    }

    TRO_ClearInterruptStatusFlags(DEMO_TRO, flags);
}
#pragma interrupt off

/*
 * Flags still latched from the previous case are cleared here. That case
 * stopped its windows before printing, so any late flag has landed by now.
 *
 * g_demoCaseID must be set before the call, since the first interrupt can
 * arrive one window after this returns.
 */
static void DEMO_StartWindows(uint32_t maxThreshold, uint32_t minThreshold, uint32_t interruptMask)
{
    tro_window_config_t sWindowConfig;

    TRO_ClearInterruptStatusFlags(DEMO_TRO, (uint32_t)kTRO_AllInterruptStatusFlags);
    g_isrFlags    = 0U;
    g_isrSnapshot = 0U;
    g_isrWindows  = 0U;

    TRO_GetDefaultWindowConfig(&sWindowConfig);
    sWindowConfig.windowSize    = DEMO_TRO_WINDOW_SIZE;
    sWindowConfig.maxThreshold  = maxThreshold;
    sWindowConfig.minThreshold  = minThreshold;
    sWindowConfig.interruptMask = interruptMask;
    (void)TRO_SetWindowConfig(DEMO_TRO, &sWindowConfig);

    TRO_EnableWindowMode(DEMO_TRO, true);
}

/* Interrupts off too, so no flag reaches the ISR between cases or after deinit. */
static void DEMO_StopWindows(void)
{
    TRO_EnableWindowMode(DEMO_TRO, false);
    TRO_DisableInterrupts(DEMO_TRO, (uint32_t)kTRO_AllInterruptEnable);
}

/*
 * Frequency guard band.
 *
 * WIN_MAX and WIN_MIN bracket the expected count, and the CPU is interrupted
 * only when tro_clk drifts out of range. Here the band is inverted so that
 * both interrupts fire on the first window.
 */
static void DEMO_GuardBandCheck(void)
{
    uint32_t u32Flags;

    g_demoCaseID = DEMO_CASE_GUARD_BAND_CHECK;
    DEMO_StartWindows(0U, TRO_WINDOW_COUNT_MAX,
                      (uint32_t)kTRO_WindowExpiredMaxInterruptEnable | (uint32_t)kTRO_WindowExpiredMinInterruptEnable);

    while (0U == (g_isrFlags & ((uint32_t)kTRO_WindowExpiredMaxFlag | (uint32_t)kTRO_WindowExpiredMinFlag)))
    {
    }

    DEMO_StopWindows();
    g_demoCaseID = DEMO_CASE_NONE;

    u32Flags = g_isrFlags;

    if (0U != (u32Flags & (uint32_t)kTRO_WindowExpiredMaxFlag))
    {
        PRINTF("above WIN_MAX interrupt\r\n");
    }
    if (0U != (u32Flags & (uint32_t)kTRO_WindowExpiredMinFlag))
    {
        PRINTF("below WIN_MIN interrupt\r\n");
    }
}

/*
 * Frequency measurement.
 *
 * Interrupt at the end of a window to read the count. The default thresholds
 * never trip. Returns the snapshot.
 */
static uint32_t DEMO_FreqMeasure(void)
{
    uint32_t u32Snapshot;

    g_demoCaseID = DEMO_CASE_FREQ_MEASURE;
    DEMO_StartWindows(TRO_WINDOW_COUNT_MAX, 0U, (uint32_t)kTRO_WindowExpiredInterruptEnable);

    while (0U == (g_isrFlags & (uint32_t)kTRO_WindowExpiredFlag))
    {
    }

    DEMO_StopWindows();
    g_demoCaseID = DEMO_CASE_NONE;

    u32Snapshot = g_isrSnapshot;
    PRINTF("window expired: %ld counts, tro_clk = %ld Hz\r\n", (long)u32Snapshot,
           (long)(u32Snapshot * DEMO_TRO_HZ_PER_COUNT));

    return u32Snapshot;
}

/*
 * Fine frequency tracking.
 *
 * REF_CLK_MULT holds the expected tro_clk to reference clock ratio, and
 * PHASE_CNT accumulates the error. It stays at 0 while the ratio holds.
 * Integrating over many windows resolves drift much finer than one window
 * can. PHASE_CNT / integration time is f_tro - REF_CLK_MULT * f_ref, in Hz.
 *
 * The ratio is rounded from a snapshot taken with DEMO_TRO_WINDOW_SIZE.
 * Windows serve only as the integration time base.
 */
static void DEMO_PhaseComparator(uint32_t snapshot)
{
    uint32_t u32Ratio;
    int32_t i32Phase;

    u32Ratio = (snapshot + (DEMO_TRO_WINDOW_SIZE / 2U)) / DEMO_TRO_WINDOW_SIZE;
    if ((0U != u32Ratio) && (u32Ratio <= TRO_REF_CLK_MULT_MAX))
    {
        PRINTF("REF_CLK_MULT = %d\r\n", (int)u32Ratio);
        (void)TRO_SetReferenceClockMultiplier(DEMO_TRO, (uint8_t)u32Ratio);

        g_demoCaseID = DEMO_CASE_PHASE_COMPARATOR;

        /* Cleared together. The two can still be one window apart. */
        TRO_ClearPhaseCounter(DEMO_TRO);
        DEMO_StartWindows(TRO_WINDOW_COUNT_MAX, 0U, (uint32_t)kTRO_WindowExpiredInterruptEnable);

        while (g_isrWindows < DEMO_TRO_PHASE_WINDOWS)
        {
        }

        i32Phase = TRO_GetPhaseCounter(DEMO_TRO);

        DEMO_StopWindows();
        g_demoCaseID = DEMO_CASE_NONE;

        if ((i32Phase >= DEMO_TRO_PHASE_SAT_POS) || (i32Phase <= DEMO_TRO_PHASE_SAT_NEG))
        {
            PRINTF("PHASE_CNT saturated at %ld: the ratio is too far from %d to integrate\r\n", (long)i32Phase,
                   (int)u32Ratio);
            PRINTF("  shorten DEMO_TRO_PHASE_WINDOWS to keep the slope in range\r\n");
        }
        else
        {
            PRINTF("PHASE_CNT = %ld over %ld windows\r\n", (long)i32Phase, (long)DEMO_TRO_PHASE_WINDOWS);
            PRINTF("  f_tro - %d x f_ref = %ld Hz\r\n", (int)u32Ratio,
                   (long)i32Phase * (long)DEMO_TRO_PHASE_RESOLUTION_HZ);
            PRINTF("  resolution %ld Hz, versus %ld Hz from one window\r\n", (long)DEMO_TRO_PHASE_RESOLUTION_HZ,
                   (long)DEMO_TRO_HZ_PER_COUNT);
        }
    }
}

/*!
 * @brief Main function
 */
int main(void)
{
    tro_config_t sTroConfig;
    uint32_t u32Snapshot;

    BOARD_InitHardware();

    PRINTF("MCUX SDK version: %s\r\n", MCUXSDK_VERSION_FULL_STR);
    PRINTF("TRO driver example\r\n");
    PRINTF("Reference clock %ld Hz, window %ld cycles\r\n", (long)DEMO_TRO_REF_CLK_FREQ, (long)DEMO_TRO_WINDOW_SIZE);

    /* Enable the TRO and apply the default configuration. */
    TRO_GetDefaultConfig(&sTroConfig);
    if (kStatus_Success != TRO_Init(DEMO_TRO, &sTroConfig))
    {
        PRINTF("TRO_Init failed.\r\n");
        while (1U)
        {
        }
    }

    PRINTF("VER_ID = 0x%08lX\r\n", (unsigned long)TRO_GetVersionId(DEMO_TRO));

    (void)EnableIRQWithPriority(DEMO_TRO_IRQn, DEMO_TRO_IRQ_PRIO);

    DEMO_GuardBandCheck();
    u32Snapshot = DEMO_FreqMeasure();
    DEMO_PhaseComparator(u32Snapshot);

    TRO_Deinit(DEMO_TRO);

    PRINTF("TRO example finished\r\n");

    while (1U)
    {
    }
}
