/*
 * Copyright 2022-2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _APP_H_
#define _APP_H_

#include "fsl_phyyt8521.h"
#include "fsl_gpt.h"

#include "soem_port.h"
#include "enet/enet.h"

#include "ethercattype.h"
#include "nicdrv.h"
#include "ethercatbase.h"
#include "ethercatmain.h"
#include "ethercatdc.h"
#include "ethercatcoe.h"
#include "ethercatfoe.h"
#include "ethercatconfig.h"
#include "ethercatprint.h"

/*******************************************************************************
 * Prototypes
 ******************************************************************************/
#define ENET_PORTS \
    {              \
        ENET_1G    \
    }
#define ENET_INDEX 0

#define ENET_1G_PORT ENET_INDEX

#define ENET_1G_NAME "ENET_1G"

/* Macro definitions for SOEM Stack*/
#define SOEM_PRIMARY_PORT      ENET_1G_PORT
#define SOEM_PRIMARY_PORT_NAME ENET_1G_NAME

#define ENET_PHY_ADDRESS BOARD_ENET1_PHY_ADDRESS
#define ENET_CLOCK_FREQ  CLOCK_GetRootClockFreq(kCLOCK_Root_Bus)

#define ENET_RXBD_NUM (1)
#define ENET_TXBD_NUM (1)

#define ENET_FRAME_MAX_FRAMELEN 1518U
#define ENET_RXBUFF_SIZE        SDK_SIZEALIGN(ENET_FRAME_MAX_FRAMELEN, ENET_BUFF_ALIGNMENT)
#define ENET_TXBUFF_SIZE        SDK_SIZEALIGN(ENET_FRAME_MAX_FRAMELEN, ENET_BUFF_ALIGNMENT)

/*! @brief GPT timer will be used to calculate the system time and delay */
#define SYSTEM_TIMER_IRQ_ID     GPT2_IRQn
#define SYSTEM_TIMER            GPT2
#define SYSTEM_TIMER_IRQHandler GPT2_IRQHandler
#define SYSTEM_TIMER_CLK_FREQ   CLOCK_GetFreq(kCLOCK_OscRc48MDiv2)

#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT == ENET_1G_PORT)) || \
    (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT == ENET_1G_PORT))
#define ENET_1G_PORT_ENABLED
#endif

/*******************************************************************************
 * Prototypes
 ******************************************************************************/
/*${prototype:start}*/
uint64_t get_system_time(void);
void system_time_wait_until_nsec(uint64_t nsec_target);
void osal_get_system_time(struct timeval *current_time);
void system_time_init(uint32_t priority, uint32_t cyclePeriod_nsec);
void BOARD_InitHardware(void);
status_t if_port_init(void);
void SysTick_Init(void);
/*${prototype:end}*/

#endif /* _APP_H_ */