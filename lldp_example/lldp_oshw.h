/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * examples/lldp_example/lldp_oshw.h
 *
 * Hardware API between the lldpd PAL and the network hardware.
 *
 * The PAL (middleware/lldpd/freertos/module/lldp_pal/) calls only the
 * functions declared here to send a frame, fetch received LLDP frames and read
 * the name, MAC and link state of a port.  Implementing this header for new
 * hardware is all that is needed to run lldpd on it; the PAL and lldpd do not
 * change.
 *
 * Implementation in this example: lldp_oshw_netc.c (NETC switch, management
 * endpoint and YT8521 PHYs of the FRDM-IMXRT1186).  Board constants are in
 * the board's lldp_board_config.h.
 *
 * Contract:
 *   - Port numbers are the switch port indices (0-based); only ports set in
 *     LLDP_BOARD_PORT_BITMAP are "active".
 *   - Nothing here blocks for long; the caller is the PAL poll loop.
 *   - Not re-entrant: the PAL calls it with lldp_pal_lock() held.
 */

#ifndef LLDP_OSHW_H_
#define LLDP_OSHW_H_

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---------------------------------------------------------------------------
 * Return codes
 *
 * Every function returns LLDP_OSHW_OK (0) or a negative code.  Use
 * lldp_oshw_strerror() to print a code.  Codes are grouped:
 *   -1..-9    : caller errors
 *   -10..-19  : initialisation errors (one per init stage)
 *   -20..-29  : run time errors
 * ------------------------------------------------------------------------ */
typedef enum
{
    LLDP_OSHW_OK            = 0,

    /* caller errors */
    LLDP_OSHW_ERR_ARG       = -1,  /*!< NULL pointer / length out of range     */
    LLDP_OSHW_ERR_PORT      = -2,  /*!< port is not an active LLDP port        */
    LLDP_OSHW_ERR_NOT_INIT  = -3,  /*!< lldp_oshw_init() has not completed     */

    /* initialisation errors */
    LLDP_OSHW_ERR_MDIO      = -10, /*!< EMDIO init / access failed             */
    LLDP_OSHW_ERR_PHY       = -11, /*!< PHY init failed                        */
    LLDP_OSHW_ERR_SWT       = -12, /*!< NETC switch init failed                */
    LLDP_OSHW_ERR_EP        = -13, /*!< management endpoint init failed        */
    LLDP_OSHW_ERR_RING      = -14, /*!< management TX/RX ring config failed    */
    LLDP_OSHW_ERR_IPF       = -15, /*!< ingress port filter rule failed        */

    /* run time errors */
    LLDP_OSHW_ERR_TX        = -20, /*!< frame could not be sent                */
    LLDP_OSHW_ERR_TX_BUSY   = -21, /*!< TX ring full, retry later              */
    LLDP_OSHW_ERR_RX        = -22, /*!< RX frame error, frame dropped          */
    LLDP_OSHW_ERR_TIMEOUT   = -23, /*!< hardware did not answer in time        */
    LLDP_OSHW_NO_FRAME      = -24  /*!< RX ring empty (not an error)           */
} lldp_oshw_status_t;

/*! @brief Compatibility alias of the old name. */
#define LLDP_OSHW_ERR_NO_FRAME  LLDP_OSHW_NO_FRAME

/*!
 * @brief Short text for a return code, e.g. "LLDP_OSHW_ERR_PHY".
 *        Never returns NULL.
 */
const char *lldp_oshw_strerror(int code);

/* ---------------------------------------------------------------------------
 * Port information
 * ------------------------------------------------------------------------ */
#define LLDP_OSHW_IFNAME_LEN  (16U)   /*!< including the terminating NUL     */
#define LLDP_OSHW_DESCR_LEN   (48U)   /*!< including the terminating NUL     */

typedef struct
{
    uint8_t port_idx;                         /*!< switch port (0-based)      */
    char    if_name[LLDP_OSHW_IFNAME_LEN];    /*!< Port ID, e.g. "swp1"       */
    char    descr[LLDP_OSHW_DESCR_LEN];       /*!< Port Description           */
    uint8_t mac_addr[6];                      /*!< port MAC address           */
    bool    link_up;                          /*!< PHY link state             */
} lldp_oshw_port_info_t;

/*!
 * @brief RX callback, called by lldp_oshw_rx_poll() for every LLDP frame.
 *
 * frame_buf is only valid during the call.
 */
typedef void (*lldp_oshw_rx_cb_t)(uint8_t        port_idx,
                                  const uint8_t *frame_buf,
                                  uint16_t       frame_len,
                                  void          *user_data);

/* ---------------------------------------------------------------------------
 * API
 * ------------------------------------------------------------------------ */

/*!
 * @brief Bring up EMDIO, PHYs, switch, endpoint, management rings and the
 *        LLDP ingress filter.  Call once before any other function.
 *
 * @retval LLDP_OSHW_OK or the code of the stage that failed.
 */
int lldp_oshw_init(void);

/*! @brief Stop the switch and endpoint (not used by the example: lldpd never stops). */
int lldp_oshw_deinit(void);

/*!
 * @brief Send one frame (DA..payload, no FCS) out of a switch port.
 *
 * The buffer is copied by the hardware before the function returns, so the
 * caller may reuse it immediately.
 */
int lldp_oshw_tx(uint8_t port_idx, const uint8_t *frame_buf, uint16_t frame_len);

/*!
 * @brief Poll the management RX ring (non-blocking).
 *
 * Delivers up to LLDP_OSHW_RX_BURST LLDP frames to rx_cb.
 *
 * @retval LLDP_OSHW_OK       at least one frame was delivered
 * @retval LLDP_OSHW_NO_FRAME ring empty
 * @retval LLDP_OSHW_ERR_RX   a bad frame was dropped
 */
int lldp_oshw_rx_poll(lldp_oshw_rx_cb_t rx_cb, void *user_data);

/*! @brief Maximum number of frames handled per lldp_oshw_rx_poll() call. */
#define LLDP_OSHW_RX_BURST  (8U)

/*! @brief Number of ports set in LLDP_BOARD_PORT_BITMAP. */
uint8_t lldp_oshw_port_count(void);

/*! @brief Fill in name, MAC and link state of an active port. */
int lldp_oshw_get_port_info(uint8_t port_idx, lldp_oshw_port_info_t *info);

#if defined(LLDP_DBG_SUPPORT) && (LLDP_DBG_SUPPORT != 0)
/* Debug helpers, compiled only when LLDP_DBG_SUPPORT is set. */
void lldp_oshw_dump_phy_scan(void);                /*!< ID of all 32 PHYs    */
void lldp_oshw_dump_statistics(uint8_t port_idx);  /*!< NETC MAC counters    */
#endif

#ifdef __cplusplus
}
#endif

#endif /* LLDP_OSHW_H_ */
