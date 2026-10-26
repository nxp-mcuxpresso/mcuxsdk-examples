/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef _APP_H_
#define _APP_H_

#include "fsl_clock.h"
#include "fsl_xspi.h"
#include "fsl_flexspi_flr.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/
/*${macro:start}*/
/*! @brief FLEXSPI follower root clock frequency (MHz). */
typedef enum _flexspi_slv_clock_freq
{
    kFLEXSPI_SLV_RootClock_50M  = 50,
    kFLEXSPI_SLV_RootClock_66M  = 66,
    kFLEXSPI_SLV_RootClock_80M  = 80,
    kFLEXSPI_SLV_RootClock_100M = 100,
    kFLEXSPI_SLV_RootClock_133M = 133,
    kFLEXSPI_SLV_RootClock_166M = 166,
    kFLEXSPI_SLV_RootClock_200M = 200,
    kFLEXSPI_SLV_RootClock_400M = 400
} flexspi_slv_clock_freq_t;

/* Single-board loopback: on-chip XSPI1 leader drives the on-chip FLEXSPI_FLR
 * follower, both in one image. Pins come from BOARD_InitXSPILeaderPins (leader,
 * PIO5 lower half) and BOARD_InitXSPI_FLRPins (follower, PIO5 upper half + CS on
 * PIO7_6). XSPI0 is the boot NOR. */
#define EXAMPLE_XSPI            MAIN__XSPI_1
#define EXAMPLE_XSPI_AMBA_BASE  0x80000000U

#define EXAMPLE_LEADER_TYPE      XSPI_Type
#define EXAMPLE_LEADER           EXAMPLE_XSPI
#define EXAMPLE_LEADER_AMBA_BASE EXAMPLE_XSPI_AMBA_BASE

#define EXAMPLE_FLEXSPI_SLV             COMM__FLEXSPI_FLR

/* Follower IO mode switch. Plain integer, not the kFLEXSPI_SLV_IOMODE_* enum: the
 * preprocessor treats enum constants as 0, so #if cannot tell the modes apart.
 * Values equal the enum, so this doubles as config.ioMode. */
#define EXAMPLE_MODE_SDRx4 0
#define EXAMPLE_MODE_SDRx8 1
#define EXAMPLE_MODE_DDRx4 2
#define EXAMPLE_MODE_DDRx8 3

#define EXAMPLE_FLEXSPI_SLV_MODE        EXAMPLE_MODE_SDRx8

#define EXAMPLE_FLEXSPI_SLV_ROOT_CLOCK  kFLEXSPI_SLV_RootClock_200M
#define EXAMPLE_MEMORY_ADDR             0
#define EXAMPLE_MEMORY_ADDR_AHB         256

/* Leader serial clock: SYSPLLDIV4 (500MHz) / 10 = 50MHz SCK. */
#define EXAMPLE_LEADER_ROOT_CLK_HZ      50000000U

/* Follower dummy cycles, and the leader read-LUT dummy (larger than the follower
 * dummy to cover the follower read-output latency). */
#define EXAMPLE_FLEXSPI_SLV_DUMMY_CYCLE 8
#define EXAMPLE_LEADER_READ_DUMMY       12

/* DDR modes run the controller in DDR mode and sample on the external DQS. */
#if (EXAMPLE_FLEXSPI_SLV_MODE == EXAMPLE_MODE_DDRx4) || \
    (EXAMPLE_FLEXSPI_SLV_MODE == EXAMPLE_MODE_DDRx8)
#define EXAMPLE_XSPI_IS_DDR 1
#else
#define EXAMPLE_XSPI_IS_DDR 0
#endif

#define MEMORY_SIZE                     0x1 /* KByte */

/* AXI base of the memory region the follower serves (driver uses bits [31:16],
 * 64KB granularity). Switch this to retarget the loopback at a different memory;
 * default is OCRAM/SRAM0 at 0x22000000. */
#define EXAMPLE_FOLLOWER_MEM_BASE                  0x22000000

#define READ_REG_STATUS 0
#define READ_MEMORY     1
#define SEND_MAILBOX    2
#define WRITE_MEMORY    3

/* Logical sequence index = mode * 4 + command, independent of the hardware LUT
 * stride (see CUSTOM_LUT_LENGTH). */
#define FOLLOWER_CMD_LUT_SEQ_IDX_READ_REG_STATUS(x) ((x) * 4 + READ_REG_STATUS)
#define FOLLOWER_CMD_LUT_SEQ_IDX_READ_MEMORY(x)     ((x) * 4 + READ_MEMORY)
#define FOLLOWER_CMD_LUT_SEQ_IDX_SEND_MAILBOX(x)    ((x) * 4 + SEND_MAILBOX)
#define FOLLOWER_CMD_LUT_SEQ_IDX_WRITE_MEMORY(x)    ((x) * 4 + WRITE_MEMORY)

/* XSPI reserves 5 LUT entries per sequence (sequence at LUT[5 * seqIndex]). */
#define CUSTOM_LUT_LENGTH ((FOLLOWER_CMD_LUT_SEQ_IDX_WRITE_MEMORY(kFLEXSPI_SLV_IOMODE_DDRx8) + 1) * 5)

#define FOLLOWER_CMD_READ_STATUS  0x00
#define FOLLOWER_CMD_READ_MEMORY  0x1F
#define FOLLOWER_CMD_SEND_MAILBOX 0xA6
#define FOLLOWER_CMD_WRITE_MEMORY 0x5B
/*${macro:end}*/

/*******************************************************************************
 * Prototypes
 ******************************************************************************/
/*${prototype:start}*/
void BOARD_InitHardware(void);
/*${prototype:end}*/

#endif /* _APP_H_ */
