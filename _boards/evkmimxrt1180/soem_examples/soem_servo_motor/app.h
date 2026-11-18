/*
 * Copyright 2024-2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _APP_H_
#define _APP_H_

/*${header:start}*/
#include "board.h"
#include "fsl_gpt.h"
#include "fsl_netc_endpoint.h"
#include "fsl_netc_switch.h"
#include "fsl_netc_mdio.h"
#include "fsl_phyrtl8211f.h"
#include "fsl_phyrtl8201.h"
#include "fsl_msgintr.h"
#include "fsl_rgpio.h"

#include "soem_port.h"
#include "netc_ep/soem_netc_ep.h"
#include "netc_ep/netc_ep.h"
#include "netc_swt/soem_netc_swt.h"
#include "netc_swt/netc_swt.h"

#include "ethercattype.h"
#include "nicdrv.h"
#include "ethercatbase.h"
#include "ethercatmain.h"
#include "ethercatdc.h"
#include "ethercatcoe.h"
#include "ethercatfoe.h"
#include "ethercatconfig.h"
#include "ethercatprint.h"
/*${header:end}*/

#define NETC_EP0_PORT         0x00U
#define NETC_SWT_PORT0        0x01U
#define NETC_SWT_PORT1        0x02U
#define NETC_SWT_PORT2        0x03U
#define NETC_SWT_PORT3        0x04U
#define NETC_EP0_PORT_NAME    "ENET4"
#define NETC_SWT_PORT0_NAME   "ENET0"
#define NETC_SWT_PORT1_NAME   "ENET1"
#define NETC_SWT_PORT2_NAME   "ENET2"
#define NETC_SWT_PORT3_NAME   "ENET3"
#define NETC_SWT_MAX_PORT_NUM 4U
#define NETC_CLK_FREQ         CLOCK_GetRootClockFreq(kCLOCK_Root_Netc)
#define NETC_SWT_PSEUDO_PORT  0x4U

/* Macro definitions for SOEM Stack*/
#define SOEM_PRIMARY_PORT      NETC_EP0_PORT
#define SOEM_PRIMARY_PORT_NAME NETC_EP0_PORT_NAME

#define SOEM_SECONDARY_PORT      NETC_SWT_PORT0
#define SOEM_SECONDARY_PORT_NAME NETC_SWT_PORT0_NAME

/* Buffer desciptor configuration. */
#define NETC_RXBD_NUM       8U
#define NETC_TXBD_NUM       8U
#define NETC_SWT_CMD_BD_NUM 8U
#define NETC_EP_BD_ALIGN    128U

#define NETC_EP_BUFF_SIZE_ALIGN   64U
#define NETC_EP_RXBUFF_SIZE       1518U
#define NETC_EP_RXBUFF_SIZE_ALIGN SDK_SIZEALIGN(NETC_EP_RXBUFF_SIZE, NETC_EP_BUFF_SIZE_ALIGN)
#define NETC_EP_TXBUFF_SIZE       1518U

#define NETC_SWT_SI kNETC_ENETC1PSI0
#define NETC_EP_SI  kNETC_ENETC0PSI0

#define BOARD_LED_RGPIO     BOARD_USER_LED_GPIO
#define BOARD_LED_RGPIO_PIN BOARD_USER_LED_GPIO_PIN

/*! @brief GPT timer will be used to calculate the system time and delay */
#define SYSTEM_TIMER_IRQ_ID     GPT1_IRQn
#define SYSTEM_TIMER            GPT1
#define SYSTEM_TIMER_IRQHandler GPT1_IRQHandler
#define SYSTEM_TIMER_CLK_FREQ   CLOCK_GetRootClockFreq(kCLOCK_Root_Gpt1)

#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT == NETC_EP0_PORT)) || \
    (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT == NETC_EP0_PORT))
#define NETC_EP0_ENABLED
#endif

#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT != NETC_EP0_PORT)) || \
    (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT != NETC_EP0_PORT))
#define NETC_SWT_ENABLED
#endif

#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT == NETC_SWT_PORT0)) || \
    (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT == NETC_SWT_PORT0))
#define NETC_SWT_PORT0_ENABLED
#endif

#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT == NETC_SWT_PORT1)) || \
    (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT == NETC_SWT_PORT1))
#define NETC_SWT_PORT1_ENABLED
#endif

#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT == NETC_SWT_PORT2)) || \
    (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT == NETC_SWT_PORT2))
#define NETC_SWT_PORT2_ENABLED
#endif

#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT == NETC_SWT_PORT3)) || \
    (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT == NETC_SWT_PORT3))
#define NETC_SWT_PORT3_ENABLED
#endif

/*******************************************************************************
 * Prototypes
 ******************************************************************************/
/*${prototype:start}*/
uint64_t get_system_time(void);
void system_time_wait_until_nsec(uint64_t nsec_target);
void osal_get_system_time(struct timeval *current_time);
void system_time_init(uint32_t priority, uint32_t cyclePeriod_nsec);
status_t BOARD_InitHardware(void);
status_t if_port_init(void);
void SysTick_Init(void);
/*${prototype:end}*/

#endif /* _APP_H_ */