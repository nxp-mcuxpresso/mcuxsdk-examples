/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef _APP_H_
#define _APP_H_

/*******************************************************************************
 * Definitions
 ******************************************************************************/
/*${macro:start}*/
/* Secure alias of the first DTCM word, rejected by the SAU in the normal world. */
#define DEMO_SEC_ADDRESS    0x30000000U
/* Normal world SRAM address that is non-secure for the SAU but secure-only in the CMPT TRDC MRC. */
#define DEMO_NONSEC_ADDRESS 0x220B1FFFU
/*${macro:end}*/

/*******************************************************************************
 * Prototypes
 ******************************************************************************/
/*${prototype:start}*/
void BOARD_InitHardware(void);
/*${prototype:end}*/

#endif /* _APP_H_ */
