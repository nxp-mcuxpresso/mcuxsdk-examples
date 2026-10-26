/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/*${header:start}*/
#include "pin_mux.h"
#include "clock_config.h"
#include "board.h"
#include "fsl_common.h"
#include "app.h"
#include "fsl_xspi.h"
#include "fsl_debug_console.h"
/*${header:end}*/

/*${function:start}*/
#if EXAMPLE_XSPI_IS_DDR
static xspi_device_ddr_config_t s_ddrConfig = {
    .enableDdr                 = true,
    .ddrDataAlignedClk         = kXSPI_DDRDataAlignedWith2xInternalRefClk,
    .enableByteSwapInOctalMode = false,
};
#endif

xspi_device_config_t deviceconfig = {
    .xspiRootClk     = EXAMPLE_LEADER_ROOT_CLK_HZ, /* Set at runtime from the actual clock root */
    .enableCknPad    = false,
    .deviceInterface = kXSPI_StrandardExtendedSPI,
    .interfaceSettings.strandardExtendedSPISettings.pageSize = 256,
    .CSHoldTime  = 3U,
    .CSSetupTime = 3U,
    .sampleClkConfig =
        {
#if EXAMPLE_XSPI_IS_DDR
            /* DDR: follower drives its own DQS, so sample on the external DQS. */
            .sampleClkSource = kXSPI_SampleClkFromExternalDQS,
#else
            /* SDR: internal DQS-pad-loopback sampling. */
            .sampleClkSource = kXSPI_SampleClkFromDqsPadLoopback,
#endif
            .dllConfig =
                {
                    .dllMode     = kXSPI_AutoUpdateMode,
                    .useRefValue = true,
                    .enableCdl8  = false,
                },
        },
#if EXAMPLE_XSPI_IS_DDR
    .ptrDeviceDdrConfig    = &s_ddrConfig,
#else
    .ptrDeviceDdrConfig    = NULL,
#endif
    .addrMode              = kXSPI_DeviceByteAddressable,
    .columnAddrWidth       = 0U,
    .enableCASInterleaving = false,
    .deviceSize[0]         = MEMORY_SIZE,
    .deviceSize[1]         = MEMORY_SIZE,
    .ptrDeviceRegInfo      = NULL,
};

/* Follower access LUT, one sequence per (mode, command). */
const uint32_t customLUT[CUSTOM_LUT_LENGTH] = {
    /* Read status register - SDRx4 */
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_READ_REG_STATUS(kFLEXSPI_SLV_IOMODE_SDRx4)] =
        XSPI_LUT_SEQ(kXSPI_Command_SDR, kXSPI_4PAD, FOLLOWER_CMD_READ_STATUS, kXSPI_Command_RADDR_SDR, kXSPI_4PAD, 0x20),
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_READ_REG_STATUS(kFLEXSPI_SLV_IOMODE_SDRx4) + 1] =
        XSPI_LUT_SEQ(kXSPI_Command_DUMMY_SDR, kXSPI_4PAD, EXAMPLE_LEADER_READ_DUMMY, kXSPI_Command_READ_SDR, kXSPI_4PAD, 0x04),

    /* Read memory - SDRx4 */
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_READ_MEMORY(kFLEXSPI_SLV_IOMODE_SDRx4)] =
        XSPI_LUT_SEQ(kXSPI_Command_SDR, kXSPI_4PAD, FOLLOWER_CMD_READ_MEMORY, kXSPI_Command_RADDR_SDR, kXSPI_4PAD, 0x20),
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_READ_MEMORY(kFLEXSPI_SLV_IOMODE_SDRx4) + 1] =
        XSPI_LUT_SEQ(kXSPI_Command_DUMMY_SDR, kXSPI_4PAD, EXAMPLE_LEADER_READ_DUMMY, kXSPI_Command_READ_SDR, kXSPI_4PAD, 0x04),

    /* Send mailbox - SDRx4 */
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_SEND_MAILBOX(kFLEXSPI_SLV_IOMODE_SDRx4)] =
        XSPI_LUT_SEQ(kXSPI_Command_SDR, kXSPI_4PAD, FOLLOWER_CMD_SEND_MAILBOX, kXSPI_Command_RADDR_SDR, kXSPI_4PAD, 0x20),
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_SEND_MAILBOX(kFLEXSPI_SLV_IOMODE_SDRx4) + 1] =
        XSPI_LUT_SEQ(kXSPI_Command_WRITE_SDR, kXSPI_4PAD, 0x04, kXSPI_Command_STOP, kXSPI_1PAD, 0),

    /* Write memory - SDRx4 */
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_WRITE_MEMORY(kFLEXSPI_SLV_IOMODE_SDRx4)] =
        XSPI_LUT_SEQ(kXSPI_Command_SDR, kXSPI_4PAD, FOLLOWER_CMD_WRITE_MEMORY, kXSPI_Command_RADDR_SDR, kXSPI_4PAD, 0x20),
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_WRITE_MEMORY(kFLEXSPI_SLV_IOMODE_SDRx4) + 1] =
        XSPI_LUT_SEQ(kXSPI_Command_WRITE_SDR, kXSPI_4PAD, 0x04, kXSPI_Command_STOP, kXSPI_1PAD, 0),

    /* Read status register - SDRx8 */
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_READ_REG_STATUS(kFLEXSPI_SLV_IOMODE_SDRx8)] =
        XSPI_LUT_SEQ(kXSPI_Command_SDR, kXSPI_8PAD, FOLLOWER_CMD_READ_STATUS, kXSPI_Command_RADDR_SDR, kXSPI_8PAD, 0x20),
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_READ_REG_STATUS(kFLEXSPI_SLV_IOMODE_SDRx8) + 1] =
        XSPI_LUT_SEQ(kXSPI_Command_DUMMY_SDR, kXSPI_8PAD, EXAMPLE_LEADER_READ_DUMMY, kXSPI_Command_READ_SDR, kXSPI_8PAD, 0x04),

    /* Read memory - SDRx8 */
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_READ_MEMORY(kFLEXSPI_SLV_IOMODE_SDRx8)] =
        XSPI_LUT_SEQ(kXSPI_Command_SDR, kXSPI_8PAD, FOLLOWER_CMD_READ_MEMORY, kXSPI_Command_RADDR_SDR, kXSPI_8PAD, 0x20),
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_READ_MEMORY(kFLEXSPI_SLV_IOMODE_SDRx8) + 1] =
        XSPI_LUT_SEQ(kXSPI_Command_DUMMY_SDR, kXSPI_8PAD, EXAMPLE_LEADER_READ_DUMMY, kXSPI_Command_READ_SDR, kXSPI_8PAD, 0x04),

    /* Send mailbox - SDRx8 */
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_SEND_MAILBOX(kFLEXSPI_SLV_IOMODE_SDRx8)] =
        XSPI_LUT_SEQ(kXSPI_Command_SDR, kXSPI_8PAD, FOLLOWER_CMD_SEND_MAILBOX, kXSPI_Command_RADDR_SDR, kXSPI_8PAD, 0x20),
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_SEND_MAILBOX(kFLEXSPI_SLV_IOMODE_SDRx8) + 1] =
        XSPI_LUT_SEQ(kXSPI_Command_WRITE_SDR, kXSPI_8PAD, 0x04, kXSPI_Command_STOP, kXSPI_1PAD, 0),

    /* Write memory - SDRx8 */
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_WRITE_MEMORY(kFLEXSPI_SLV_IOMODE_SDRx8)] =
        XSPI_LUT_SEQ(kXSPI_Command_SDR, kXSPI_8PAD, FOLLOWER_CMD_WRITE_MEMORY, kXSPI_Command_RADDR_SDR, kXSPI_8PAD, 0x20),
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_WRITE_MEMORY(kFLEXSPI_SLV_IOMODE_SDRx8) + 1] =
        XSPI_LUT_SEQ(kXSPI_Command_WRITE_SDR, kXSPI_8PAD, 0x04, kXSPI_Command_STOP, kXSPI_1PAD, 0),

    /* Read status register - DDRx4 */
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_READ_REG_STATUS(kFLEXSPI_SLV_IOMODE_DDRx4)] =
        XSPI_LUT_SEQ(kXSPI_Command_DDR, kXSPI_4PAD, FOLLOWER_CMD_READ_STATUS, kXSPI_Command_RADDR_DDR, kXSPI_4PAD, 0x20),
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_READ_REG_STATUS(kFLEXSPI_SLV_IOMODE_DDRx4) + 1] =
        XSPI_LUT_SEQ(kXSPI_Command_DUMMY_SDR, kXSPI_4PAD, EXAMPLE_FLEXSPI_SLV_DUMMY_CYCLE, kXSPI_Command_READ_DDR, kXSPI_4PAD, 0x04),
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_READ_REG_STATUS(kFLEXSPI_SLV_IOMODE_DDRx4) + 2] =
        XSPI_LUT_SEQ(kXSPI_Command_STOP, kXSPI_1PAD, 0, 0, 0, 0),

    /* Read memory - DDRx4 */
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_READ_MEMORY(kFLEXSPI_SLV_IOMODE_DDRx4)] =
        XSPI_LUT_SEQ(kXSPI_Command_DDR, kXSPI_4PAD, FOLLOWER_CMD_READ_MEMORY, kXSPI_Command_RADDR_DDR, kXSPI_4PAD, 0x20),
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_READ_MEMORY(kFLEXSPI_SLV_IOMODE_DDRx4) + 1] =
        XSPI_LUT_SEQ(kXSPI_Command_DUMMY_SDR, kXSPI_4PAD, EXAMPLE_LEADER_READ_DUMMY, kXSPI_Command_READ_DDR, kXSPI_4PAD, 0x04),

    /* Send mailbox - DDRx4 */
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_SEND_MAILBOX(kFLEXSPI_SLV_IOMODE_DDRx4)] =
        XSPI_LUT_SEQ(kXSPI_Command_DDR, kXSPI_4PAD, FOLLOWER_CMD_SEND_MAILBOX, kXSPI_Command_RADDR_DDR, kXSPI_4PAD, 0x20),
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_SEND_MAILBOX(kFLEXSPI_SLV_IOMODE_DDRx4) + 1] =
        XSPI_LUT_SEQ(kXSPI_Command_WRITE_DDR, kXSPI_4PAD, 0x04, kXSPI_Command_STOP, kXSPI_1PAD, 0),

    /* Write memory - DDRx4 */
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_WRITE_MEMORY(kFLEXSPI_SLV_IOMODE_DDRx4)] =
        XSPI_LUT_SEQ(kXSPI_Command_DDR, kXSPI_4PAD, FOLLOWER_CMD_WRITE_MEMORY, kXSPI_Command_RADDR_DDR, kXSPI_4PAD, 0x20),
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_WRITE_MEMORY(kFLEXSPI_SLV_IOMODE_DDRx4) + 1] =
        XSPI_LUT_SEQ(kXSPI_Command_WRITE_DDR, kXSPI_4PAD, 0x04, kXSPI_Command_STOP, kXSPI_1PAD, 0),

    /* Read status register - DDRx8 */
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_READ_REG_STATUS(kFLEXSPI_SLV_IOMODE_DDRx8)] =
        XSPI_LUT_SEQ(kXSPI_Command_SDR, kXSPI_8PAD, FOLLOWER_CMD_READ_STATUS, kXSPI_Command_RADDR_DDR, kXSPI_8PAD, 0x20),
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_READ_REG_STATUS(kFLEXSPI_SLV_IOMODE_DDRx8) + 1] =
        XSPI_LUT_SEQ(kXSPI_Command_READ_DDR, kXSPI_8PAD, 0x04, kXSPI_Command_STOP, kXSPI_1PAD, 0),

    /* Read memory - DDRx8 */
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_READ_MEMORY(kFLEXSPI_SLV_IOMODE_DDRx8)] =
        XSPI_LUT_SEQ(kXSPI_Command_SDR, kXSPI_8PAD, FOLLOWER_CMD_READ_MEMORY, kXSPI_Command_RADDR_DDR, kXSPI_8PAD, 0x20),
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_READ_MEMORY(kFLEXSPI_SLV_IOMODE_DDRx8) + 1] =
        XSPI_LUT_SEQ(kXSPI_Command_DUMMY_SDR, kXSPI_8PAD, EXAMPLE_LEADER_READ_DUMMY, kXSPI_Command_READ_DDR, kXSPI_8PAD, 0x04),

    /* Send mailbox - DDRx8 */
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_SEND_MAILBOX(kFLEXSPI_SLV_IOMODE_DDRx8)] =
        XSPI_LUT_SEQ(kXSPI_Command_SDR, kXSPI_8PAD, FOLLOWER_CMD_SEND_MAILBOX, kXSPI_Command_RADDR_DDR, kXSPI_8PAD, 0x20),
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_SEND_MAILBOX(kFLEXSPI_SLV_IOMODE_DDRx8) + 1] =
        XSPI_LUT_SEQ(kXSPI_Command_WRITE_DDR, kXSPI_8PAD, 0x04, kXSPI_Command_STOP, kXSPI_1PAD, 0),

    /* Write memory - DDRx8 */
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_WRITE_MEMORY(kFLEXSPI_SLV_IOMODE_DDRx8)] =
        XSPI_LUT_SEQ(kXSPI_Command_SDR, kXSPI_8PAD, FOLLOWER_CMD_WRITE_MEMORY, kXSPI_Command_RADDR_DDR, kXSPI_8PAD, 0x20),
    [5 * FOLLOWER_CMD_LUT_SEQ_IDX_WRITE_MEMORY(kFLEXSPI_SLV_IOMODE_DDRx8) + 1] =
        XSPI_LUT_SEQ(kXSPI_Command_WRITE_DDR, kXSPI_8PAD, 0x04, kXSPI_Command_STOP, kXSPI_1PAD, 0),
};

/* Set the follower serial root clock (COMM XSPIR root). */
void FLEXSPI_SLV_ClkRootFrq(flexspi_slv_clock_freq_t clock_freq)
{
    clock_root_config_t rootCfg = {0};

    switch (clock_freq)
    {
        case kFLEXSPI_SLV_RootClock_50M:
            rootCfg.mux = (uint8_t)kCLOCK_XSPIR_ClockRoot_SYSPLLDIV4;
            rootCfg.div = 10;
            break;
        case kFLEXSPI_SLV_RootClock_100M:
            rootCfg.mux = (uint8_t)kCLOCK_XSPIR_ClockRoot_SYSPLLDIV4;
            rootCfg.div = 5;
            break;
        case kFLEXSPI_SLV_RootClock_200M:
            rootCfg.mux = (uint8_t)kCLOCK_XSPIR_ClockRoot_SYSPLLDIV4;
            rootCfg.div = 3;
            break;
        case kFLEXSPI_SLV_RootClock_400M:
            rootCfg.mux = (uint8_t)kCLOCK_XSPIR_ClockRoot_SYSPLLDIV4;
            rootCfg.div = 1;
            break;
        default:
            rootCfg.mux = (uint8_t)kCLOCK_XSPIR_ClockRoot_SYSPLLDIV4;
            rootCfg.div = 4;
            break;
    }
    CLOCK_SetRootClock(kCLOCK_Root_COMM_xspir_rootclk, &rootCfg);
}

/* Gate XSPI1's register clock and set its serial clock to SYSPLLDIV4 (500MHz) / 10
 * = 50MHz SCK. */
static void loop_init_xspi1_leader_clock(void)
{
    uint32_t v;

    /* XSPI1 register clock gate (CGC_ROOT LPCG). */
    MAIN__CCM->CGC_ROOT[(uint32_t)kCLOCK_MAIN_xspi1 - (uint32_t)kCLOCK_MAIN_START].SLICE_CONTROL |=
        CCM_SLICE_CONTROL_LPCG_CFG_MASK;
    __DSB();
    __ISB();

    /* xspi1_fclk (CLOCK_ROOT[2]) -> SYSPLLDIV4 / 10 = 50MHz. */
    v  = MAIN__CCM->CLOCK_ROOT[2].SLICE_CONTROL;
    v &= ~(CCM_SLICE_CONTROL_MUX_MASK | CCM_SLICE_CONTROL_DIV_MASK | CCM_SLICE_CONTROL_SND_DIV_MASK);
    v |= CCM_SLICE_CONTROL_MUX((uint32_t)kCLOCK_XSPI1_ClockRoot_SYSPLLDIV4) | CCM_SLICE_CONTROL_DIV(1U - 1U) |
         CCM_SLICE_CONTROL_SND_DIV(10U - 1U);
    MAIN__CCM->CLOCK_ROOT[2].SLICE_CONTROL = v;
    __DSB();
    __ISB();
    (void)MAIN__CCM->CLOCK_ROOT[2].SLICE_CONTROL; /* CM85 posted-write read-back flush */

    deviceconfig.xspiRootClk = CLOCK_GetRootClockFreq(kCLOCK_Root_MAIN_xspi1_fclk_divided);
}

void BOARD_InitHardware(void)
{
    BOARD_CommonSetting();
    BOARD_InitXSPIFLRPins();
    FLEXSPI_SLV_ClkRootFrq(EXAMPLE_FLEXSPI_SLV_ROOT_CLOCK);
    loop_init_xspi1_leader_clock();
    BOARD_InitXSPILeaderPins();
}
/*${function:end}*/
