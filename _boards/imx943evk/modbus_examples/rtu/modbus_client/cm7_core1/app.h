/*
 * Copyright 2025-2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef _APP_H_
#define _APP_H_

/*${header:start}*/
#include "board.h"
#include "fsl_rgpio.h"
#include "fsl_lpuart.h"
#include "fsl_tpm.h"
/*${header:end}*/

/* Get source clock for LPIT driver */
#define DEMO_LPUART            LPUART11
#define DEMO_LPUART_INSTANCE_IDX (11U)
#define LPUART_CLOCK_ROOT      kCLOCK_Lpuart11
#define DEMO_LPUART_CLK_FREQ   CLOCK_GetRate(LPUART_CLOCK_ROOT)
#define DEMO_LPUART_IRQn       LPUART11_IRQn
#define DEMO_LPUART_IRQHandler LPUART11_IRQHandler

/* define instance */
#define BOARD_TPM TPM6

/* Interrupt number and interrupt handler for the TPM instance used */
#define BOARD_TPM_IRQ_NUM TPM6_IRQn
#define BOARD_TPM_HANDLER TPM6_IRQHandler

/* Get source clock for TPM driver */
#define LPTPM6_CLOCK_ROOT kCLOCK_Tpm6
#define TPM_SOURCE_CLOCK CLOCK_GetRate(LPTPM6_CLOCK_ROOT)

#define MB_MASTER_DELAY_US_CONVERT              (200000 )
#define MB_MASTER_TIMEOUT_US_RESPOND            (100000 )

#define LPTPM5_CLOCK_ROOT kCLOCK_Tpm5

/*******************************************************************************
 * Prototypes
 ******************************************************************************/
/*${prototype:start}*/
void BOARD_InitHardware(void);
/*${prototype:end}*/

#endif /* _APP_H_ */