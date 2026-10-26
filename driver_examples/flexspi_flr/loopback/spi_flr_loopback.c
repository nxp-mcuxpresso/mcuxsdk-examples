/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdio.h>
#include <string.h>
#include "fsl_flexspi_flr.h"
#include "app.h"
#include "spi_flr_loopback_ops.h"
#include "fsl_debug_console.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/
#define FOLLOWER_STATUS_AXI_ACCESS \
    (FLEXSPI_SLV_MODULE_STATUS_ALLOWAXIWR_MASK | FLEXSPI_SLV_MODULE_STATUS_ALLOWAXIRD_MASK)

#ifndef FOLLOWER_READY_WAIT_100MS_COUNT
#define FOLLOWER_READY_WAIT_100MS_COUNT 100U
#endif

/*******************************************************************************
 * Variables
 ******************************************************************************/
static char *io_mode[4] = {"SDRx4", "SDRx8", "DDRx4", "DDRx8"};
/* 4-byte aligned (the follower-served region is Device Memory under the MPU). */
SDK_ALIGN(static char s_follower_write_buffer[256], 4);
SDK_ALIGN(static char s_follower_read_buffer[256], 4);

/*******************************************************************************
 * Code
 ******************************************************************************/
void flexspi_flr_callback(FLEXSPI_SLV_Type *base, flexspi_slv_handle_t *handle)
{
    uint32_t mailBox[FLEXSPI_SLV_SPIMAIL_COUNT] = {0};
    size_t rdCount, wrCount;

    if ((handle->intrMask & (uint32_t)kFLEXSPI_SLV_ErrorCommandFlag) != 0U)
    {
        (void)PRINTF("[Follower](interrupt) Error command!\r\n");
    }
    if ((handle->intrMask & ((uint32_t)kFLEXSPI_SLV_WriteOverflowFlag | (uint32_t)kFLEXSPI_SLV_ReadUnderflowFlag)) != 0U)
    {
        FLEXSPI_SLV_GetOutOfRangeCounts(base, &rdCount, &wrCount);
        (void)PRINTF("[Follower](interrupt) Write error count = %u. Read error count = %u!\r\n", wrCount, rdCount);
    }
    if ((handle->intrMask & (uint32_t)kFLEXSPI_SLV_MailInterruptFlag) != 0U)
    {
        (void)PRINTF("[Follower](interrupt) Mailbox data: ");
        for (uint32_t i = 0; i < FLEXSPI_SLV_SPIMAIL_COUNT; i++)
        {
            mailBox[i] = FLEXSPI_SLV_GetMailboxData(base, i);
            (void)PRINTF("Box[%u] 0x%X. ", i, mailBox[i]);
        }
        (void)PRINTF("\r\n");
    }
}

int main(void)
{
    flexspi_slv_config_t config;
    flexspi_slv_handle_t handle;
    status_t status;
    uint32_t slvStatus = 0;
    uint32_t mailBoxStatus;
    uint8_t strLen;

    BOARD_InitHardware();

    PRINTF("MCUX SDK version: %s\r\n", MCUXSDK_VERSION_FULL_STR);
    PRINTF("\r\nSPI Follower single-board loopback\r\n");
    PRINTF("[Follower] Root Clock: %dMHz, IO Mode: %s\r\n", EXAMPLE_FLEXSPI_SLV_ROOT_CLOCK,
           io_mode[EXAMPLE_FLEXSPI_SLV_MODE]);

    FLEXSPI_SLV_GetDefaultConfig(&config);
    config.ioMode             = EXAMPLE_FLEXSPI_SLV_MODE;
    config.baseAddr1          = EXAMPLE_FOLLOWER_MEM_BASE;
    config.baseAddr2          = EXAMPLE_FOLLOWER_MEM_BASE;
    config.addrRange1         = MEMORY_SIZE;
    config.addrRange2         = MEMORY_SIZE;
    config.rxWatermark        = 32;
    config.txWatermark        = kFLEXSPI_SLV_Write_Watermark_256Bytes;
    config.readRegCmd         = FLEXSPI_SLV_CMD_DDR(FOLLOWER_CMD_READ_STATUS);
    config.readRegDummyCycle  = EXAMPLE_FLEXSPI_SLV_DUMMY_CYCLE;
    config.writeRegCmd        = FLEXSPI_SLV_CMD_DDR(FOLLOWER_CMD_SEND_MAILBOX);
    config.readMemCmd1        = FLEXSPI_SLV_CMD_DDR(FOLLOWER_CMD_READ_MEMORY);
    config.readMemDummyCycle1 = EXAMPLE_FLEXSPI_SLV_DUMMY_CYCLE;
    config.writeMemCmd1       = FLEXSPI_SLV_CMD_DDR(FOLLOWER_CMD_WRITE_MEMORY);

    FLEXSPI_SLV_Init(EXAMPLE_FLEXSPI_SLV, &config);
    FLEXSPI_SLV_InterruptCreateHandle(EXAMPLE_FLEXSPI_SLV, &handle, flexspi_flr_callback,
                                      kFLEXSPI_SLV_AllInterruptFlags);
    PRINTF("[Follower] Initialized.\r\n");

    status = leader_init(EXAMPLE_LEADER);
    if (status != kStatus_Success)
    {
        PRINTF("[Leader] Initialization failed (%d)!\r\n", status);
        return -1;
    }
    PRINTF("[Leader] Initialized.\r\n");

    PRINTF("[Leader] Wait for follower ready...\r\n");
    for (uint32_t timeout = 0; timeout < FOLLOWER_READY_WAIT_100MS_COUNT; timeout++)
    {
        status = leader_status_get(EXAMPLE_LEADER, &slvStatus);
        if (status == kStatus_Success)
        {
            break;
        }
        SDK_DelayAtLeastUs(100000, SystemCoreClock);
    }
    if (status != kStatus_Success)
    {
        PRINTF("[Leader] Failed to read follower status (%d)!\r\n", status);
        return -1;
    }
    PRINTF("[Leader] Follower status: 0x%X\r\n", slvStatus);
    if ((slvStatus & FOLLOWER_STATUS_AXI_ACCESS) != FOLLOWER_STATUS_AXI_ACCESS)
    {
        PRINTF("[Leader] Follower AXI read/write access is not allowed (0x%X)!\r\n", slvStatus);
        return -1;
    }

    PRINTF("[Leader] Sending mailbox messages to the follower...\r\n");
    for (uint32_t i = FLEXSPI_SLV_SPIMAIL_COUNT - 1U; i < FLEXSPI_SLV_SPIMAIL_COUNT; i--)
    {
        do
        {
            status = leader_status_get(EXAMPLE_LEADER, &slvStatus);
            if (status != kStatus_Success)
            {
                PRINTF("[Leader] Failed to read follower status (%d)!\r\n", status);
                return -1;
            }
        } while ((slvStatus & FLEXSPI_SLV_MODULE_STATUS_REGRWIDLE_MASK) == 0U);

        status = leader_send_mailbox(EXAMPLE_LEADER, (uint8_t)i, (i == 0U) ? 1U : i);
        if (status != kStatus_Success)
        {
            PRINTF("[Leader] Send mailbox %u failed (%d)!\r\n", i, status);
            return -1;
        }
    }

    PRINTF("[Leader] Waiting for follower mailbox interrupt handling...\r\n");
    for (uint32_t timeout = 0; timeout < FOLLOWER_READY_WAIT_100MS_COUNT; timeout++)
    {
        status = leader_get_mailbox(EXAMPLE_LEADER, 0U, &mailBoxStatus);
        if (status == kStatus_Success)
        {
            break;
        }
        SDK_DelayAtLeastUs(100000, SystemCoreClock);
    }
    if (status != kStatus_Success)
    {
        PRINTF("[Leader] Failed to read follower status (%d)!\r\n", status);
        return -1;
    }
    PRINTF("[Leader] Mailbox test passed.\r\n");

    do
    {
        status = leader_status_get(EXAMPLE_LEADER, &slvStatus);
        if (status != kStatus_Success)
        {
            PRINTF("[Leader] Failed to read follower status (%d)!\r\n", status);
            return -1;
        }
    } while ((slvStatus & FLEXSPI_SLV_MODULE_STATUS_WIP_MASK) != 0U);

    do
    {
        status = leader_status_get(EXAMPLE_LEADER, &slvStatus);
        if (status != kStatus_Success)
        {
            PRINTF("[Leader] Failed to read follower status (%d)!\r\n", status);
            return -1;
        }
    } while ((slvStatus & FLEXSPI_SLV_MODULE_STATUS_AXIREADIDLE_MASK) == 0U);

    /* Write a string into the follower-served memory, read it back, compare. */
    sprintf(s_follower_write_buffer, "[%s] FLR single-board loopback write/read test!", __TIME__);
    strLen = (uint8_t)(strlen(s_follower_write_buffer) + 1U);
    PRINTF("[Leader] Writing follower memory: %s\r\n", s_follower_write_buffer);

    status = leader_write_memory(EXAMPLE_LEADER, EXAMPLE_MEMORY_ADDR, (uint32_t *)s_follower_write_buffer, strLen);
    if (status != kStatus_Success)
    {
        PRINTF("[Leader] Write memory failed (%d)!\r\n", status);
        return -1;
    }

    (void)memset(s_follower_read_buffer, 0, sizeof(s_follower_read_buffer));
    status = leader_read_memory(EXAMPLE_LEADER, EXAMPLE_MEMORY_ADDR, (uint32_t *)s_follower_read_buffer, strLen);
    if (status != kStatus_Success)
    {
        PRINTF("[Leader] Read memory failed (%d)!\r\n", status);
        return -1;
    }
    PRINTF("[Leader] Read back: %s\r\n", s_follower_read_buffer);

    if (memcmp(s_follower_read_buffer, s_follower_write_buffer, strLen) != 0)
    {
        PRINTF("[Leader] Data mismatch!\r\n");
        return -1;
    }

    PRINTF("\r\nPASS - SPI leader read/wrote the SPI follower memory.\r\n");
    while (1)
    {
    }
}
