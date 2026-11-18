/*
 * Copyright 2022-2026NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _APP_H_
#define _APP_H_

#include "fsl_phyrtl8211f.h"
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
        ENET1      \
    }
#define ENET_INDEX 0

#define ENET_PORT ENET_INDEX

#define ENET_NAME "ENET1"

/* Macro definitions for SOEM Stack*/
#define SOEM_PRIMARY_PORT      ENET_PORT
#define SOEM_PRIMARY_PORT_NAME ENET_NAME

#define ENET_PHY_ADDRESS 0x01U
#define ENET_CLOCK_FREQ  CLOCK_GetFreq(kCLOCK_EnetIpgClk)

#define ENET_RXBD_NUM (1)
#define ENET_TXBD_NUM (1)

#define ENET_FRAME_MAX_FRAMELEN 1518U
#define ENET_RXBUFF_SIZE        SDK_SIZEALIGN(ENET_FRAME_MAX_FRAMELEN, ENET_BUFF_ALIGNMENT)
#define ENET_TXBUFF_SIZE        SDK_SIZEALIGN(ENET_FRAME_MAX_FRAMELEN, ENET_BUFF_ALIGNMENT)

/*! @brief GPT timer will be used to calculate the system time and delay */
#define SYSTEM_TIMER_IRQ_ID     GPT1_IRQn
#define SYSTEM_TIMER            GPT1
#define SYSTEM_TIMER_IRQHandler GPT1_IRQHandler
#define SYSTEM_TIMER_CLK_FREQ                                                               \
    (CLOCK_GetPllFreq(kCLOCK_SystemPll1Ctrl) / (CLOCK_GetRootPreDivider(kCLOCK_RootGpt1)) / \
     (CLOCK_GetRootPostDivider(kCLOCK_RootGpt1)) / 2) /* SYSTEM PLL1 DIV2 */

#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT == ENET_PORT)) || \
    (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT == ENET_PORT))
#define ENET_PORT_ENABLED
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