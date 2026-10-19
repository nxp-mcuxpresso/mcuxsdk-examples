/*
 * Copyright 2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef _APP_H_
#define _APP_H_

/*${header:start}*/
#include "board.h"
#include "fsl_netc_endpoint.h"
#include "fsl_netc_switch.h"
#include "fsl_netc_mdio.h"
#include "fsl_phyrtl8211f.h"
#include "fsl_phydp8384x.h"
#include "fsl_gpt.h"

#include "fsl_netc_phy_wrapper.h"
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


/*******************************************************************************
 * Definitions
 ******************************************************************************/
/*${macro:start}*/
/*
 * Network interfaces mapping
 *
 * +--------------------------------------------------------------------------+
 * | MAC               | Instance | ETH  | index       | MII protocol         |
 * +--------------------------------------------------------------------------+
 * | switch mac0       | sw port0 | eth0 | port0/link0 | SGMII/RGMII/MII/RMII |
 * +--------------------------------------------------------------------------+
 * | switch mac1       | sw port1 | eth1 | port1/link1 | SGMII/RGMII/MII/RMII |
 * +--------------------------------------------------------------------------+
 * | switch mac2       | sw port2 | eth2 | port2/link2 | RGMII/RMII/RevMII    |
 * +--------------------------------------------------------------------------+
 * | switch pseudo mac | sw port3 |      |             |                      |
 * +--------------------------------------------------------------------------+
 * | enetc mac3        | enetc0   | eth2 | port3/link3 | RGMII/RMII/RevMII    |
 * +--------------------------------------------------------------------------+
 * | enetc mac4        | enetc1   | eth3 | port4/link4 | RGMII/RMII/RevMII    |
 * +--------------------------------------------------------------------------+
 * | enetc mac5        | enetc2   | eth4 | port5/link5 | RGMII/RMII/RevMII    |
 * +--------------------------------------------------------------------------+
 * | enetc pseudo mac  | enetc3   |      |             |                      |
 * +--------------------------------------------------------------------------+
 */

/* Port used */
#define NETC_EP0_PORT  0x00U
#define NETC_EP1_PORT  0x01U
#define NETC_SWT_PORT0 0x02U
#define NETC_SWT_PORT1 0x03U
#define NETC_SWT_PORT2 0x04U

#define NETC_EP0_PORT_NAME   "ETH0"
#define NETC_EP1_PORT_NAME   "ETH1"
#define NETC_SWT_PORT0_NAME  "ETH2"
#define NETC_SWT_PORT1_NAME  "ETH3"
#define NETC_SWT_PORT2_NAME  "ETH4"

/* End-point port */
#define NETC_EP_MAX_NUM 2U
#define NETC_EP_SI                      \
    {                                      \
        kNETC_ENETC1PSI0, kNETC_ENETC2PSI0 \
    }


/* Switch port */
#define NETC_SWT_MAX_PORT_NUM     3U
#define NETC_SWT_USED_PORT_BITMAP 0x7U
#define NETC_SWT_PSEUDO_PORT      0x3U
#define NETC_SWT_SI               kNETC_ENETC3PSI0

#define NETC_PHY_ADDR \
    {                       \
        0x6U, 0x7U, 0x2U, 0x3U, 0x5U        \
    }

/* Buffer desciptor configuration. */
// #define NETC_EP_RING_NUM          1U
// #define NETC_EP_RXBD_NUM          8U
// #define NETC_EP_TXBD_NUM          8U
// #define NETC_EP_BD_ALIGN          128U
// #define NETC_EP_BUFF_SIZE_ALIGN   64U
// #define NETC_EP_RXBUFF_SIZE       1518U
// #define NETC_EP_RXBUFF_SIZE_ALIGN SDK_SIZEALIGN(NETC_EP_RXBUFF_SIZE, NETC_EP_BUFF_SIZE_ALIGN)

#define NETC_RXBD_NUM          8U
#define NETC_TXBD_NUM          8U
#define NETC_EP_BD_ALIGN          128U

#define NETC_EP_BUFF_SIZE_ALIGN   64U
#define NETC_EP_RXBUFF_SIZE       1518U
#define NETC_EP_RXBUFF_SIZE_ALIGN SDK_SIZEALIGN(NETC_EP_RXBUFF_SIZE, NETC_EP_BUFF_SIZE_ALIGN)
#define NETC_EP_TXBUFF_SIZE       1518U


/* Macro definitions for SOEM Stack*/
#define SOEM_PRIMARY_PORT              NETC_EP0_PORT
#define SOEM_PRIMARY_PORT_NAME         NETC_EP0_PORT_NAME

#define SOEM_SECONDARY_PORT            NETC_SWT_PORT0
#define SOEM_SECONDARY_PORT_NAME       NETC_SWT_PORT0_NAME

/* Buffer desciptor configuration. */
#ifdef SOEM_SECONDARY_PORT
#define SOEM_PORT_NUM          2U
#else
#define SOEM_PORT_NUM          1U
#endif

#define BOARD_LED_RGPIO          GPIO2
#define BOARD_LED_RGPIO_PIN      31U


/*! @brief GPT timer will be used to calculate the system time and delay */
#define SYSTEM_TIMER_IRQ_ID     GPT1_IRQn
#define SYSTEM_TIMER            GPT1
#define SYSTEM_TIMER_IRQHandler  GPT1_IRQHandler
#define SYSTEM_TIMER_CLK_FREQ    CLOCK_GetRate(kCLOCK_Gpt1)

#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT == NETC_EP0_PORT)) || \
     (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT == NETC_EP0_PORT))
#define NETC_EP0_ENABLED
#endif

#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT == NETC_EP1_PORT)) || \
     (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT == NETC_EP1_PORT))
#define NETC_EP1_ENABLED
#endif

#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT == NETC_SWT_PORT0)) || \
     (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT == NETC_SWT_PORT0))
#define NETC_SWT_PORT0_ENABLED
#endif

#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT == NETC_SWT_PORT1)) || \
     (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT == NETC_SWT_PORT1))
#define NETC_SWT_PORT1_ENABLED
#endif

#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT == NETC_SWT_PORT1)) || \
     (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT == NETC_SWT_PORT2))
#define NETC_SWT_PORT2_ENABLED
#endif


#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT >= NETC_SWT_PORT0)) || \
    (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT >= NETC_SWT_PORT0))
#define NETC_SWT_ENABLED
#endif

/*******************************************************************************
 * Prototypes
 ******************************************************************************/
/*${prototype:start}*/
uint64_t get_system_time(void);
void system_time_wait_until_nsec (uint64_t nsec_target);
void osal_get_system_time(struct timeval *current_time);
void system_time_init(uint32_t priority, uint32_t  cyclePeriod_nsec);
status_t BOARD_InitHardware(void);
status_t if_port_init(void);
/*${prototype:end}*/

#endif /* _APP_H_ */