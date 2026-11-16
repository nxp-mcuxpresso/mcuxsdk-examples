/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "fsl_xspi_edma.h"
#include "fsl_debug_console.h"
#include "fsl_llc.h"
#include "app.h"

extern edma_handle_t dmaTxHandle;

void xspi_callback(XSPI_Type *base, xspi_edma_handle_t *handle, status_t status, void *userData)
{
    (void)base;
    (void)handle;
    (void)status;
    (void)userData;
}

status_t xspi_hyper_ram_dmacommand_write_data(XSPI_Type *base, uint32_t address, uint32_t *buffer, uint32_t length)
{
    uint32_t cacheAddress = EXAMPLE_XSPI_AMBA_BASE + address;
    uint32_t timeoutUs    = 0U;
    edma_transfer_config_t transfer;
    status_t status;

    (void)base;

    SCB_CleanInvalidateDCache_by_Addr((uint32_t *)(uintptr_t)cacheAddress, (int32_t)length);
    (void)LLC_CleanInvalidateCacheByRange(cacheAddress, length);

    EDMA_ClearChannelStatusFlags(EXAMPLE_XSPI_DMA, XSPI_TX_DMA_CHANNEL,
                                 (uint32_t)kEDMA_DoneFlag | (uint32_t)kEDMA_ErrorFlag | (uint32_t)kEDMA_InterruptFlag);
    EDMA_PrepareTransfer(&transfer, buffer, 4U, (void *)(uintptr_t)cacheAddress, 4U, length, length,
                         kEDMA_MemoryToMemory);
    status = EDMA_SubmitTransfer(&dmaTxHandle, &transfer);
    if (status != kStatus_Success)
    {
        PRINTF("PSRAM eDMA: submit failed: status=0x%x\r\n", (unsigned int)status);
        return status;
    }
    EDMA_DisableChannelInterrupts(EXAMPLE_XSPI_DMA, XSPI_TX_DMA_CHANNEL, (uint32_t)kEDMA_MajorInterruptEnable);
    EDMA_TriggerChannelStart(EXAMPLE_XSPI_DMA, XSPI_TX_DMA_CHANNEL);

    while (timeoutUs < 100000U)
    {
        uint32_t flags = EDMA_GetChannelStatusFlags(EXAMPLE_XSPI_DMA, XSPI_TX_DMA_CHANNEL);

        if ((flags & (uint32_t)kEDMA_ErrorFlag) != 0U)
        {
            status = kStatus_Fail;
            break;
        }
        if ((flags & (uint32_t)kEDMA_DoneFlag) != 0U)
        {
            EDMA_ClearChannelStatusFlags(EXAMPLE_XSPI_DMA, XSPI_TX_DMA_CHANNEL, (uint32_t)kEDMA_DoneFlag);
            break;
        }
        SDK_DelayAtLeastUs(10U, SystemCoreClock);
        timeoutUs += 10U;
    }
    if (timeoutUs >= 100000U)
    {
        status = kStatus_Timeout;
    }
    if (status != kStatus_Success)
    {
        EDMA_AbortTransfer(&dmaTxHandle);
    }
    SCB_InvalidateDCache_by_Addr((uint32_t *)(uintptr_t)cacheAddress, (int32_t)length);
    (void)LLC_CleanInvalidateCacheByRange(cacheAddress, length);

    return status;
}
