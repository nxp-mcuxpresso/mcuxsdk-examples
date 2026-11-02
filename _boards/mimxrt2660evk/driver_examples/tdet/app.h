/*
 * Copyright 2026 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef _APP_H_
#define _APP_H_

/*******************************************************************************
 * Definitions
 ******************************************************************************/
/*${macro:start}*/
#define TAMPER_INTERRUPT VBAT__TDET_IRQn

#define TAMPER_PASSIVE        kTDET_TamperTamperPin0
#define TAMPER_PASSIVE_STATUS kTDET_StatusTamperPinTamper0
#define TAMPER_PASSIVE_EXTPIN kTDET_ExternalTamper0
/* Active tamper pair: TAMPER1 (PIO0_3, J51-3) drives, TAMPER0 (PIO0_2, J51-2) receives.
 * Connect J51-2 to J51-3 for the "No tampering detected on active tamper" result. */
#define TAMPER_TX        kTDET_TamperTamperPin1
#define TAMPER_TX_STATUS kTDET_StatusTamperPinTamper1
#define TAMPER_TX_EXTPIN kTDET_ExternalTamper1
#define TAMPER_RX        kTDET_TamperTamperPin0
#define TAMPER_RX_STATUS kTDET_StatusTamperPinTamper0
#define TAMPER_RX_EXTPIN kTDET_ExternalTamper0
/*${macro:end}*/

/*******************************************************************************
 * Prototypes
 ******************************************************************************/
/*${prototype:start}*/
void BOARD_InitHardware(void);
/*${prototype:end}*/

#endif /* _APP_H_ */
