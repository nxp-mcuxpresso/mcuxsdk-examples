/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * examples/_boards/frdmimxrt1186/lldp_example/lldp_board_netc.h
 *
 * SDK dependent board settings of the NETC port (lldp_oshw_netc.c).
 * lldp_board_config.h holds the plain constants; this header needs the SDK
 * driver headers and is therefore only included by lldp_oshw_netc.c.
 *
 * To port the example to another NETC board (for example the MIMXRT1180-EVK)
 * provide these two headers for the board; lldp_oshw_netc.c, lldp_pal.c and
 * the lldpd stack stay unchanged.
 */

#ifndef LLDP_BOARD_NETC_H_
#define LLDP_BOARD_NETC_H_

#include "fsl_clock.h"
#include "fsl_netc.h"
#include "fsl_phyyt8521.h"

/* MII configuration of the external switch ports. */
#define LLDP_BOARD_MII_MODE    kNETC_RgmiiMode
#define LLDP_BOARD_MII_SPEED   kNETC_MiiSpeed1000M
#define LLDP_BOARD_MII_DUPLEX  kNETC_MiiFullDuplex

/* Clock of the EMDIO controller (MDC is derived from it). */
#define LLDP_BOARD_NETC_CLK_HZ()  CLOCK_GetRootClockFreq(kCLOCK_Root_Netc)

/* PHY driver of the board and its MDIO resource type ({write, read}). */
#define LLDP_BOARD_PHY_OPS     (&phyyt8521_ops)
typedef phy_yt8521_resource_t  lldp_board_phy_res_t;

#endif /* LLDP_BOARD_NETC_H_ */
