/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/*
 * STM timer setup for supporting FreeRTOS runtime task statistics
 */
#ifndef _STM_CONFIG_H_
#define _STM_CONFIG_H_

#include "FreeRTOS.h"
#include "FreeRTOSConfig.h"
#if ((configGENERATE_RUN_TIME_STATS == 1) && defined(HAL_TIMER_PRECISION_1_US))

void vConfigureTimerForRunTimeStats(void);
unsigned long vGetTimerForRunTimeStats(void);

#endif /* ((configGENERATE_RUN_TIME_STATS == 1) && defined(HAL_TIMER_PRECISION_1_US)) */

#endif /* _STM_CONFIG_H_ */
