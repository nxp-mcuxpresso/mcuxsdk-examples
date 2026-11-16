/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef _APP_H_
#define _APP_H_

#include "board.h"

/*${macro:start}*/
#define EXAMPLE_XSPI MAIN__XSPI_1

/* AHB uses the LLC window; IP commands use the corresponding direct window. */
#define EXAMPLE_XSPI_AMBA_BASE        0x88000000U
#define EXAMPLE_XSPI_AMBA_BASE_DIRECT 0x80000000U

/* Byte range swept by the example in 1 KB steps. */
#define DRAM_SIZE 0x8000U

/* LUT sequence indices for the RevB W958D6 HyperBus PSRAM. */
#define HYPERRAM_CMD_LUT_SEQ_IDX_BURST_READ  0
#define HYPERRAM_CMD_LUT_SEQ_IDX_BURST_WRITE 1
#define HYPERRAM_CMD_LUT_SEQ_IDX_REG_READ    2
#define HYPERRAM_CMD_LUT_SEQ_IDX_REG_WRITE   3
#define CUSTOM_LUT_LENGTH                    80

/* DMA related. */
#define EXAMPLE_XSPI_DMA                  MAIN__EDMA5
#define EXAMPLE_XSPI_USE_EDMA_CHANNEL_MUX 1
#define XSPI_TX_DMA_CHANNEL               0U
#define XSPI_RX_DMA_CHANNEL               1U
#define XSPI_TX_DMA_REQUEST_SOURCE        kDmaRequestMux0MainXSPI1Tx
#define XSPI_RX_DMA_REQUEST_SOURCE        kDmaRequestMux0MainXSPI1Rx
/*${macro:end}*/

/*******************************************************************************
 * Prototypes
 ******************************************************************************/
/*${prototype:start}*/
void BOARD_InitHardware(void);
/*${prototype:end}*/

#endif /* _APP_H_ */
