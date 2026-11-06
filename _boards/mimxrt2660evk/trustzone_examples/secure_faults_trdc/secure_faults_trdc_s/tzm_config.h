/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _TZM_CONFIG_H_
#define _TZM_CONFIG_H_

#include <stdint.h>

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */

/*! @brief Configure SAU, SCB security bits and the TCM gate units for the normal world. */
void BOARD_InitTEE(void);

/*! @brief Configure the TRDC access policy that is specific to the TrustZone demo. */
void BOARD_InitTRDC(void);

/*! @brief Request the TRDC from ELE and configure the TrustZone environment.
 *
 * Called from SystemInitHook() as early as possible after reset.
 */
void BOARD_InitTrustZone(void);

/*! @brief Print and clear the first pending CMPT TRDC domain error. */
void APP_PrintTrdcErr(void);

/*! @brief Discard all pending MAIN and CMPT TRDC domain errors (call before a test case). */
void APP_ClearTrdcErr(void);

#if defined(__cplusplus)
}
#endif

#endif /* _TZM_CONFIG_H_ */
