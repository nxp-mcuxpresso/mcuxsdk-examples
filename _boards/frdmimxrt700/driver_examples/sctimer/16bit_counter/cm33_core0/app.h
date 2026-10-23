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
#define DEMO_SCT_BASE_PTR       SCT0
#define SCTIMER_CLK_FREQ        CLOCK_GetSctClkFreq()
#define DEMO_FIRST_SCTIMER_OUT  kSCTIMER_Out_6
#define DEMO_SECOND_SCTIMER_OUT kSCTIMER_Out_7
/*${macro:end}*/

/*******************************************************************************
 * Prototypes
 ******************************************************************************/
/*${prototype:start}*/
void BOARD_InitHardware(void);
/*${prototype:end}*/

#endif /* _APP_H_ */
