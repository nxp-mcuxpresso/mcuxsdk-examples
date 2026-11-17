/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * examples/_boards/frdmimxrt1186/lldp_example/lldp_board_config.h
 *
 * Board constants for the lldpd example on the FRDM-IMXRT1186 (CM33).
 *
 * This is the one place where board facts live: which switch ports are used,
 * PHY addresses, MAC address, buffer sizes, and the texts advertised in the
 * LLDP TLVs.  The PAL and the hardware layer read their values from here, so a
 * new board mainly means a new copy of this file (plus lldp_board_netc.h).
 *
 * Symbols the PAL needs: LLDP_BOARD_MAX_PORTS, LLDP_BOARD_ACTIVE_PORTS,
 * LLDP_BOARD_MAX_FRAME_LEN, LLDP_BOARD_SYSTEM_NAME, LLDP_BOARD_SYSTEM_DESC,
 * LLDP_BOARD_ETH_ALEN, and LLDP_BOARD_UNAME_* (for the uname() stub).
 *
 * Hardware topology
 * -----------------
 *   SWT port 0..3 : external ports, RGMII 1G, YT8521 PHY (only the ports set
 *                   in LLDP_BOARD_PORT_BITMAP are used)
 *   SWT port 4    : internal management port (ENETC1 PSI0)
 */

#ifndef LLDP_BOARD_CONFIG_FRDMIMXRT1186_H_
#define LLDP_BOARD_CONFIG_FRDMIMXRT1186_H_

/* ---------------------------------------------------------------------------
 * Ports
 * ------------------------------------------------------------------------ */

/* Bit n set: switch port n is used for LLDP. */
#define LLDP_BOARD_PORT_BITMAP   (0x05U)

/* Number of external switch ports handled by the driver. */
#define LLDP_BOARD_MAX_PORTS     (4U)

/* Number of ports set in LLDP_BOARD_PORT_BITMAP. */
#define LLDP_BOARD_ACTIVE_PORTS  (2U)

/* Management (internal) switch port. */
#define LLDP_BOARD_MGMT_PORT     (4U)


/* ---------------------------------------------------------------------------
 * PHY (YT8521) MDIO addresses, indexed by switch port
 * ------------------------------------------------------------------------ */
#define LLDP_BOARD_PHY_ADDR_PORT0  (0x05U)
#define LLDP_BOARD_PHY_ADDR_PORT1  (0x00U)  /* not wired on the board */
#define LLDP_BOARD_PHY_ADDR_PORT2  (0x04U)
#define LLDP_BOARD_PHY_ADDR_PORT3  (0x00U)  /* not wired on the board */

#define LLDP_BOARD_PHY_ADDR_TABLE                                         \
    {                                                                     \
        LLDP_BOARD_PHY_ADDR_PORT0, LLDP_BOARD_PHY_ADDR_PORT1,             \
        LLDP_BOARD_PHY_ADDR_PORT2, LLDP_BOARD_PHY_ADDR_PORT3              \
    }

/* ---------------------------------------------------------------------------
 * Frames and descriptor rings
 * ------------------------------------------------------------------------ */
#define LLDP_BOARD_MAX_FRAME_LEN   (1504U)  /* one RX buffer / RX frame     */
/* NETC RX buffer size: the DMA aligns every RX buffer address to 64 bytes, so
 * the size must be a multiple of 64 (1504 is not: odd buffers start at +32 and
 * the frame lands 32 bytes before the buffer). */
#define LLDP_BOARD_RX_BUFF_SIZE    (1536U)  /* 24 x 64                      */
#define LLDP_BOARD_MIN_FRAME_LEN   (14U)    /* Ethernet header (RX check)   */
#define LLDP_BOARD_MIN_TX_LEN      (16U)    /* NETC minimum TX buffer       */
#define LLDP_BOARD_TXBD_NUM        (8U)
#define LLDP_BOARD_RXBD_NUM        (8U)
#define LLDP_BOARD_CMDBD_NUM       (8U)
#define LLDP_BOARD_BD_ALIGN        (128U)   /* NETC BD ring alignment       */
#define LLDP_BOARD_BUF_ALIGN       (64U)    /* frame buffer alignment       */
#define LLDP_BOARD_CACHE_LINE      (32U)    /* CM33 data cache line         */
#define LLDP_BOARD_ETH_ALEN        (6U)
#define LLDP_BOARD_ETHERTYPE_LLDP  (0x88CCU)

/* ---------------------------------------------------------------------------
 * Timing
 * ------------------------------------------------------------------------ */

/* Give up waiting for the EMDIO busy flag after this many polls (~50 ms). */
#define LLDP_BOARD_EMDIO_TIMEOUT_LOOPS (2000000U)

/* Settling time after the IERB lock (NETC warm reset). */
#define LLDP_BOARD_IERB_SETTLE_US      (50000U)

/* lldp_oshw_init() waits up to this long (all ports together) for the PHY link
 * to come up after auto-negotiation starts.  0 = do not wait.  Ports without a
 * cable make the wait last the full time. */
#ifndef LLDP_BOARD_LINK_WAIT_MS
#define LLDP_BOARD_LINK_WAIT_MS        (5000U)
#endif
#define LLDP_BOARD_LINK_POLL_MS        (50U)

/* ---------------------------------------------------------------------------
 * Management endpoint base MAC address.
 * Port N uses the base MAC with the last byte increased by N.
 *
 * LLDP_BOARD_EP_MAC_BASE is the fallback.  With LLDP_BOARD_MAC_FROM_CHIP_ID = 1
 * (default) the base MAC is built from the unique chip ID instead, so that two
 * boards running the same image get different MAC addresses and chassis IDs.
 * Set it to 0 to use the fixed address.
 * ------------------------------------------------------------------------ */
#ifndef LLDP_BOARD_MAC_FROM_CHIP_ID
#define LLDP_BOARD_MAC_FROM_CHIP_ID  (1)
#endif
#define LLDP_BOARD_EP_MAC_BASE  { 0x00, 0x04, 0x9F, 0x04, 0x11, 0x86 }

/* ---------------------------------------------------------------------------
 * Identification (TLV contents)
 *   System Name         LLDP_BOARD_SYSTEM_NAME   (shell: configure system hostname)
 *   System Description  LLDP_BOARD_SYSTEM_DESC   (shell: configure system description)
 *   Port ID             LLDP_BOARD_IFNAME_FMT
 *   Port Description    LLDP_BOARD_PORT_DESCR_FMT
 * ------------------------------------------------------------------------ */
#define LLDP_BOARD_SYSTEM_NAME  "frdmimxrt1186"
#define LLDP_BOARD_SYSTEM_DESC  "NXP FRDM-IMXRT1186 - lldpd 1.0.19 (FreeRTOS)"

/* Port ID is the interface name (LLDP_BOARD_IFNAME_FMT), Port Description
 * is LLDP_BOARD_PORT_DESCR_FMT.  Both take the switch port index (%u). */
#define LLDP_BOARD_IFNAME_FMT      "swp%u"
#define LLDP_BOARD_PORT_DESCR_FMT  "FRDM-IMXRT1186 switch port %u"

/* Values returned by the uname() compat stub (freertos/pal/compat/sys/utsname.h). */
#define LLDP_BOARD_UNAME_SYSNAME   "FreeRTOS"
#define LLDP_BOARD_UNAME_NODENAME  LLDP_BOARD_SYSTEM_NAME
#define LLDP_BOARD_UNAME_RELEASE   "10.5.1"
#define LLDP_BOARD_UNAME_VERSION   "MCUX-SDK-26.12.00"
#define LLDP_BOARD_UNAME_MACHINE   "arm-cortex-m33"

/* Upper bound of lldpd hardware entries (overrides the default in the
 * middleware config.h). */
#undef  LLDPD_MAX_IFACES
#define LLDPD_MAX_IFACES  LLDP_BOARD_ACTIVE_PORTS

/* ---------------------------------------------------------------------------
 * Debug support: 0 = off (default), 1 = verbose init / TX / RX traces plus
 * the PHY scan and port statistics helpers of lldp_oshw_netc.c.
 * Enable with the LLDP_DBG_SUPPORT_VAL switch in reconfig.cmake.
 * ------------------------------------------------------------------------ */
#ifndef LLDP_DBG_SUPPORT
#define LLDP_DBG_SUPPORT  0
#endif

#endif /* LLDP_BOARD_CONFIG_FRDMIMXRT1186_H_ */
