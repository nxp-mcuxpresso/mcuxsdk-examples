/*
 * Copyright 2026 NXP
 *
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/*${header:start}*/
#include "pin_mux.h"
#include "clock_config.h"
#include "board.h"
#include "fsl_common.h"
#include "app.h"
#include "fsl_flexspi.h"
#include "fsl_dma.h"
#include "fsl_inputmux.h"
#include "fsl_power.h"
#include "fsl_reset.h"
/*${header:end}*/

/*${function:start}*/
extern void DMA0_DriverIRQHandler(void);
flexspi_device_config_t deviceconfig = {
    .flexspiRootClk       = 130000000U,
    .flashSize            = FLASH_SIZE,
    .CSIntervalUnit       = kFLEXSPI_CsIntervalUnit1SckCycle,
    .CSInterval           = 2,
    .CSHoldTime           = 3,
    .CSSetupTime          = 3,
    .dataValidTime        = 0,
    .columnspace          = 0,
    .enableWordAddress    = 0,
    .AWRSeqIndex          = NOR_CMD_LUT_SEQ_IDX_WRITE,
    .AWRSeqNumber         = 1,
    .ARDSeqIndex          = NOR_CMD_LUT_SEQ_IDX_READ_FAST_QUAD,
    .ARDSeqNumber         = 1,
    .AHBWriteWaitUnit     = kFLEXSPI_AhbWriteWaitUnit2AhbCycle,
    .AHBWriteWaitInterval = 0,
};

AT_QUICKACCESS_SECTION_DATA(uint32_t customLUT[CUSTOM_LUT_LENGTH]) = {
    /* ---------- Normal read (03h), 1-1-1, 24-bit address ----------
     * Used for slow/fallback reads. Max clock 66 MHz.               */
    [4 * NOR_CMD_LUT_SEQ_IDX_READ_NORMAL] =
        FLEXSPI_LUT_SEQ(kFLEXSPI_Command_SDR, kFLEXSPI_1PAD, 0x03,
                        kFLEXSPI_Command_RADDR_SDR, kFLEXSPI_1PAD, 0x18),
    [4 * NOR_CMD_LUT_SEQ_IDX_READ_NORMAL + 1] =
        FLEXSPI_LUT_SEQ(kFLEXSPI_Command_READ_SDR, kFLEXSPI_1PAD, 0x04,
                        kFLEXSPI_Command_STOP, kFLEXSPI_1PAD, 0),

    /* ---------- Fast Read (0Bh), 1-1-1, 24-bit address + 8 dummy clocks ----------
     * Supports up to 133 MHz (DC[1:0]=00 default = 8 dummy for Fast Read). */
    [4 * NOR_CMD_LUT_SEQ_IDX_READ_FAST] =
        FLEXSPI_LUT_SEQ(kFLEXSPI_Command_SDR, kFLEXSPI_1PAD, 0x0B,
                        kFLEXSPI_Command_RADDR_SDR, kFLEXSPI_1PAD, 0x18),
    [4 * NOR_CMD_LUT_SEQ_IDX_READ_FAST + 1] =
        FLEXSPI_LUT_SEQ(kFLEXSPI_Command_DUMMY_SDR, kFLEXSPI_1PAD, 0x08,
                        kFLEXSPI_Command_READ_SDR, kFLEXSPI_1PAD, 0x04),

    /* ---------- Fast Read Quad I/O (EBh), 1-4-4, 24-bit address ----------
     * Sequence: EBh | A[23:0] on 4 pads | M[7:0]=F0h on 4 pads (2 clocks,
     * non-continuous mode) | 4 dummy clocks on 4 pads | data on 4 pads.
     * DC[1:0]=00 default: 2 mode + 4 dummy = 6 cycles total -> 108 MHz.   */
    [4 * NOR_CMD_LUT_SEQ_IDX_READ_FAST_QUAD] =
        FLEXSPI_LUT_SEQ(kFLEXSPI_Command_SDR, kFLEXSPI_1PAD, 0xEB,
                        kFLEXSPI_Command_RADDR_SDR, kFLEXSPI_4PAD, 0x18),
    [4 * NOR_CMD_LUT_SEQ_IDX_READ_FAST_QUAD + 1] =
        FLEXSPI_LUT_SEQ(kFLEXSPI_Command_MODE8_SDR, kFLEXSPI_4PAD, 0xF0,
                        kFLEXSPI_Command_DUMMY_SDR, kFLEXSPI_4PAD, 0x04),
    [4 * NOR_CMD_LUT_SEQ_IDX_READ_FAST_QUAD + 2] =
        FLEXSPI_LUT_SEQ(kFLEXSPI_Command_READ_SDR, kFLEXSPI_4PAD, 0x04,
                        kFLEXSPI_Command_STOP, kFLEXSPI_1PAD, 0x00),

    /* ---------- Write Enable (06h) ---------- */
    [4 * NOR_CMD_LUT_SEQ_IDX_WRITEENABLE] =
        FLEXSPI_LUT_SEQ(kFLEXSPI_Command_SDR, kFLEXSPI_1PAD, 0x06,
                        kFLEXSPI_Command_STOP, kFLEXSPI_1PAD, 0),

    /* ---------- Sector Erase 4 KB (20h), 24-bit address ---------- */
    [4 * NOR_CMD_LUT_SEQ_IDX_ERASESECTOR] =
        FLEXSPI_LUT_SEQ(kFLEXSPI_Command_SDR, kFLEXSPI_1PAD, 0x20,
                        kFLEXSPI_Command_RADDR_SDR, kFLEXSPI_1PAD, 0x18),

    /* ---------- Page Program single (02h), 1-1-1, 24-bit address ---------- */
    [4 * NOR_CMD_LUT_SEQ_IDX_PAGEPROGRAM_SINGLE] =
        FLEXSPI_LUT_SEQ(kFLEXSPI_Command_SDR, kFLEXSPI_1PAD, 0x02,
                        kFLEXSPI_Command_RADDR_SDR, kFLEXSPI_1PAD, 0x18),
    [4 * NOR_CMD_LUT_SEQ_IDX_PAGEPROGRAM_SINGLE + 1] =
        FLEXSPI_LUT_SEQ(kFLEXSPI_Command_WRITE_SDR, kFLEXSPI_1PAD, 0x04,
                        kFLEXSPI_Command_STOP, kFLEXSPI_1PAD, 0),

    /* ---------- Quad Input Page Program (32h), 1-1-4, 24-bit address ----------
     * Instruction and address on 1 pad; data clocked in on 4 pads.
     * QE bit must be set before using this command.                           */
    [4 * NOR_CMD_LUT_SEQ_IDX_PAGEPROGRAM_QUAD] =
        FLEXSPI_LUT_SEQ(kFLEXSPI_Command_SDR, kFLEXSPI_1PAD, 0x32,
                        kFLEXSPI_Command_RADDR_SDR, kFLEXSPI_1PAD, 0x18),
    [4 * NOR_CMD_LUT_SEQ_IDX_PAGEPROGRAM_QUAD + 1] =
        FLEXSPI_LUT_SEQ(kFLEXSPI_Command_WRITE_SDR, kFLEXSPI_4PAD, 0x04,
                        kFLEXSPI_Command_STOP, kFLEXSPI_1PAD, 0),

    /* ---------- Read JEDEC ID (9Fh) ---------- */
    [4 * NOR_CMD_LUT_SEQ_IDX_READID] =
        FLEXSPI_LUT_SEQ(kFLEXSPI_Command_SDR, kFLEXSPI_1PAD, 0x9F,
                        kFLEXSPI_Command_READ_SDR, kFLEXSPI_1PAD, 0x04),

    /* ---------- Write Status Register-2 (31h) ----------
     * Used to set QE bit (bit 1 of SR-2). Write 0x02 to enable Quad mode.
     * Must be preceded by Write Enable (06h).                               */
    [4 * NOR_CMD_LUT_SEQ_IDX_WRITESTATUSREG] =
        FLEXSPI_LUT_SEQ(kFLEXSPI_Command_SDR, kFLEXSPI_1PAD, 0x31,
                        kFLEXSPI_Command_WRITE_SDR, kFLEXSPI_1PAD, 0x01),

    /* ---------- Dummy write - no-op for AHB write triggers ---------- */
    [4 * NOR_CMD_LUT_SEQ_IDX_WRITE] =
        FLEXSPI_LUT_SEQ(kFLEXSPI_Command_STOP, kFLEXSPI_1PAD, 0x0,
                        kFLEXSPI_Command_STOP, kFLEXSPI_1PAD, 0x0),

    /* ---------- Read Status Register-1 (05h) ----------
     * BUSY = bit 0 of SR-1. Poll until 0 to confirm idle.           */
    [4 * NOR_CMD_LUT_SEQ_IDX_READSTATUSREG] =
        FLEXSPI_LUT_SEQ(kFLEXSPI_Command_SDR, kFLEXSPI_1PAD, 0x05,
                        kFLEXSPI_Command_READ_SDR, kFLEXSPI_1PAD, 0x04),

    /* ---------- Chip Erase (C7h) ---------- */
    [4 * NOR_CMD_LUT_SEQ_IDX_ERASECHIP] =
        FLEXSPI_LUT_SEQ(kFLEXSPI_Command_SDR, kFLEXSPI_1PAD, 0xC7,
                        kFLEXSPI_Command_STOP, kFLEXSPI_1PAD, 0),
};

dma_handle_t dmaTxHandle = {0};
dma_handle_t dmaRxHandle = {0};

static void CopyRamFunc(void)
{
#if defined(__GNUC__) && defined(COPY_RAM_FUNC) && COPY_RAM_FUNC
    /* Only need to handle GCC. For other toolchain, the ram function has been copied. */
    extern uint32_t __RAM_FUNCTION_FLASH_START[];
    extern uint32_t __ramfunc_start__[];
    extern uint32_t __ramfunc_end__[];

    const uint32_t *src = __RAM_FUNCTION_FLASH_START;
    uint32_t *dst       = __ramfunc_start__;

    /* Copy the code from flash to ram. */
    while (dst < (uint32_t *)__ramfunc_end__)
    {
        *dst = *src;
        dst++;
        src++;
    }
#endif
}

void BOARD_InitHardware(void)
{
    CopyRamFunc();

    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitDebugConsole();

    CLOCK_EnableClock(kCLOCK_Flexspi);
    RESET_ClearPeripheralReset(kFLEXSPI_RST_SHIFT_RSTn);

    /* DMA init */
    DMA_Init(EXAMPLE_DMA);

    DMA_EnableChannel(EXAMPLE_DMA, EXAMPLE_TX_CHANNEL);
    DMA_EnableChannel(EXAMPLE_DMA, EXAMPLE_RX_CHANNEL);
    DMA_CreateHandle(&dmaTxHandle, EXAMPLE_DMA, EXAMPLE_TX_CHANNEL);
    DMA_CreateHandle(&dmaRxHandle, EXAMPLE_DMA, EXAMPLE_RX_CHANNEL);

#if defined(ENABLE_RAM_VECTOR_TABLE)
    InstallIRQHandler(DMA0_IRQn, (uint32_t)DMA0_DriverIRQHandler);
#endif
}

/*${function:end}*/
