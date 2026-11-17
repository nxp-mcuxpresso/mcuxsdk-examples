/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * examples/lldp_example/lldp_oshw_netc.c
 *
 * Implementation of lldp_oshw.h for boards with a NETC switch (i.MX RT118x).
 * Uses the SDK drivers fsl_netc_switch / fsl_netc_endpoint / fsl_netc_mdio.
 * Does not use the RTOS.
 *
 * Hardware model
 * --------------
 *   external switch ports (swp0..3)  RGMII, one YT8521 PHY each, only the ports
 *                                    in LLDP_BOARD_PORT_BITMAP are enabled
 *   management port (port 4)         internal, connected to the endpoint
 *                                    ENETC1 PSI0, which the CPU reads / writes
 *
 * Frame path
 * ----------
 *   TX: the frame is copied into a DMA buffer and queued on the switch
 *       management TX ring; a management tag selects the egress port.
 *   RX: LLDP frames must not be forwarded to the other port but delivered to
 *       the CPU.  Two ways, selected at build time by LLDP_OSHW_USE_FDB:
 *         1 (default) static FDB entries for the three LLDP group addresses
 *                     (01-80-C2-00-00-0E / -03 / -00) forward to the
 *                     management port;
 *         0           ingress port filter (IPF) rules redirect EtherType
 *                     0x88CC of every used port to the management port.
 *       The frame arrives on RX ring 0 of the endpoint; the switch tag
 *       tells the source port.  Frames are copied out (no zero copy).
 *
 * Init order (lldp_oshw_init): EMDIO -> PHYs -> IERB lock -> switch ->
 * endpoint -> management rings -> frame steering -> wait for link.
 *
 * Board specific values (ports, PHY addresses, MAC, ring sizes) come from
 * lldp_board_config.h and lldp_board_netc.h.
 */

#include "lldp_oshw.h"
#include "lldp_board_config.h"
#include "lldp_board_netc.h"

#include "fsl_common.h"
#include "fsl_cache.h"
#include "fsl_debug_console.h"
#include "fsl_netc_ierb.h"
#include "fsl_netc_mdio.h"
#include "fsl_netc_endpoint.h"
#include "fsl_netc_switch.h"
#include "fsl_silicon_id.h"

#include <stdio.h>
#include <string.h>

/* 1 = forward the LLDP group addresses to the management port with static FDB
 *     entries (default),
 * 0 = redirect EtherType 0x88CC with ingress port filter (IPF) rules. */
#ifndef LLDP_OSHW_USE_FDB
#define LLDP_OSHW_USE_FDB  1
#endif

#if LLDP_OSHW_USE_FDB
/* Filtering ID of the LLDP FDB entries. */
#define LLDP_OSHW_FDB_FID  (1U)
#endif

/* ---------------------------------------------------------------------------
 * Logging.  LLDP_LOG always prints (errors); LLDP_TRACE only in debug builds.
 * ------------------------------------------------------------------------ */
#define LLDP_LOG(fmt, ...) PRINTF("[lldp_oshw] " fmt "\r\n", ##__VA_ARGS__)

#if LLDP_DBG_SUPPORT
#define LLDP_TRACE(fmt, ...) LLDP_LOG(fmt, ##__VA_ARGS__)
#else
#define LLDP_TRACE(fmt, ...) do { } while (0)
#endif

/* Run one init stage, print and return its code on failure. */
#define LLDP_STAGE(name, call)                                         \
    do                                                                 \
    {                                                                  \
        int stage_rc_ = (call);                                        \
        if (stage_rc_ != LLDP_OSHW_OK)                                 \
        {                                                              \
            LLDP_LOG("%s init failed: %s", (name),                     \
                     lldp_oshw_strerror(stage_rc_));                   \
            return stage_rc_;                                          \
        }                                                              \
        LLDP_LOG("%s init OK", (name));                              \
    } while (0)

/* ---------------------------------------------------------------------------
 * Hardware memory
 *
 * Descriptor rings and RX buffers are read/written by the NETC DMA and live
 * in the non-cacheable section.  Rings must be aligned to 128 bytes.
 * ------------------------------------------------------------------------ */
AT_NONCACHEABLE_SECTION_ALIGN(static netc_tx_bd_t  s_tx_bd[LLDP_BOARD_TXBD_NUM],       LLDP_BOARD_BD_ALIGN);
AT_NONCACHEABLE_SECTION_ALIGN(static netc_rx_bd_t  s_rx_bd[LLDP_BOARD_RXBD_NUM],       LLDP_BOARD_BD_ALIGN);
AT_NONCACHEABLE_SECTION_ALIGN(static netc_cmd_bd_t s_swt_cmd_bd[LLDP_BOARD_CMDBD_NUM], LLDP_BOARD_BD_ALIGN);
AT_NONCACHEABLE_SECTION_ALIGN(static netc_cmd_bd_t s_ep_cmd_bd[LLDP_BOARD_CMDBD_NUM],  LLDP_BOARD_BD_ALIGN);
AT_NONCACHEABLE_SECTION_ALIGN(static uint8_t s_rx_buff[LLDP_BOARD_RXBD_NUM][LLDP_BOARD_RX_BUFF_SIZE], LLDP_BOARD_BD_ALIGN);

/*
 * TX frame buffers.  SWT_SendFrame() only queues the buffer, the DMA reads it
 * later, while lldpd frees its packet as soon as send() returns.  Therefore
 * every frame is copied into one of these buffers (used round robin, one per
 * TX descriptor) and the data cache is cleaned.
 */
static uint8_t s_tx_buf[LLDP_BOARD_TXBD_NUM][LLDP_BOARD_MAX_FRAME_LEN]
    __attribute__((aligned(LLDP_BOARD_BUF_ALIGN)));

/* One received frame at a time; consumed by the RX callback before the next
 * frame is read.  The per-port copy is made by the PAL (s_rx_slot[]). */
static uint8_t s_rx_frame[LLDP_BOARD_MAX_FRAME_LEN]
    __attribute__((aligned(LLDP_BOARD_BUF_ALIGN)));

/* ---------------------------------------------------------------------------
 * Driver state
 * ------------------------------------------------------------------------ */
static struct
{
    swt_handle_t          swt;
    ep_handle_t           ep;
    swt_config_t          swt_cfg;
    ep_config_t           ep_cfg;
    swt_transfer_config_t xfer_cfg;

    netc_bdr_config_t     ep_bdr_cfg;
    netc_tx_bdr_config_t  ep_tx_bdr_cfg;
    netc_rx_bdr_config_t  ep_rx_bdr_cfg;

    netc_tx_frame_info_t  tx_dirty[LLDP_BOARD_TXBD_NUM];
    uint64_t              rx_buff_addr[LLDP_BOARD_RXBD_NUM];

    netc_mdio_handle_t    emdio;
    lldp_board_phy_res_t  phy_res[LLDP_BOARD_MAX_PORTS];
    phy_handle_t          phy[LLDP_BOARD_MAX_PORTS];
    uint8_t               base_mac[LLDP_BOARD_ETH_ALEN];
    uint8_t               port_mac[LLDP_BOARD_MAX_PORTS][LLDP_BOARD_ETH_ALEN];

    uint8_t               tx_slot;
    bool                  initialised;
} s_oshw;

/* ---------------------------------------------------------------------------
 * Helpers
 * ------------------------------------------------------------------------ */
static inline bool s_port_active(uint8_t port_idx)
{
    return (port_idx < LLDP_BOARD_MAX_PORTS) &&
           (((LLDP_BOARD_PORT_BITMAP >> port_idx) & 1U) != 0U);
}

const char *lldp_oshw_strerror(int code)
{
    switch (code)
    {
        case LLDP_OSHW_OK:           return "OK";
        case LLDP_OSHW_ERR_ARG:      return "ERR_ARG";
        case LLDP_OSHW_ERR_PORT:     return "ERR_PORT";
        case LLDP_OSHW_ERR_NOT_INIT: return "ERR_NOT_INIT";
        case LLDP_OSHW_ERR_MDIO:     return "ERR_MDIO";
        case LLDP_OSHW_ERR_PHY:      return "ERR_PHY";
        case LLDP_OSHW_ERR_SWT:      return "ERR_SWT";
        case LLDP_OSHW_ERR_EP:       return "ERR_EP";
        case LLDP_OSHW_ERR_RING:     return "ERR_RING";
        case LLDP_OSHW_ERR_IPF:      return "ERR_IPF";
        case LLDP_OSHW_ERR_TX:       return "ERR_TX";
        case LLDP_OSHW_ERR_TX_BUSY:  return "ERR_TX_BUSY";
        case LLDP_OSHW_ERR_RX:       return "ERR_RX";
        case LLDP_OSHW_ERR_TIMEOUT:  return "ERR_TIMEOUT";
        case LLDP_OSHW_NO_FRAME:     return "NO_FRAME";
        default:                     return "UNKNOWN";
    }
}

/* ---------------------------------------------------------------------------
 * EMDIO access with a timeout.  The SDK helpers wait without a bound, so the
 * registers are accessed directly (Clause 22).
 * ------------------------------------------------------------------------ */
#define LLDP_EMDIO_HW  ((netc_mdio_hw_t *)(uintptr_t)&EMDIO_BASE->EMDIO_CFG)

/* First failing MDIO access (for the PHY_Init diagnostic). */
static struct
{
    bool     valid;
    char     op;       /* 'R' read, 'W' write                         */
    uint8_t  phy;
    uint8_t  reg;
    int      rc;
    uint32_t cfg;      /* EMDIO_CFG at the time of the failure        */
} s_mdio_fail;

static void s_mdio_note_fail(char op, uint8_t phy, uint8_t reg, int rc, uint32_t cfg)
{
    if (!s_mdio_fail.valid)
    {
        s_mdio_fail.valid = true;
        s_mdio_fail.op    = op;
        s_mdio_fail.phy   = phy;
        s_mdio_fail.reg   = reg;
        s_mdio_fail.rc    = rc;
        s_mdio_fail.cfg   = cfg;
    }
}

static status_t s_emdio_wait_idle(void)
{
    uint32_t loops = LLDP_BOARD_EMDIO_TIMEOUT_LOOPS;

    while ((LLDP_EMDIO_HW->EMDIO_CFG & ENETC_PF_EMDIO_EMDIO_CFG_BSY1_MASK) != 0U)
    {
        if (--loops == 0U)
        {
            return kStatus_Timeout;
        }
    }
    return kStatus_Success;
}

static status_t s_mdio_write(uint8_t phyAddr, uint8_t regAddr, uint16_t data)
{
    status_t rc = s_emdio_wait_idle();

    if (rc != kStatus_Success)
    {
        return rc;
    }
    LLDP_EMDIO_HW->EMDIO_CFG &= ~ENETC_PF_EMDIO_EMDIO_CFG_ENC45_MASK;
    LLDP_EMDIO_HW->EMDIO_CTL  = ENETC_PF_EMDIO_EMDIO_CTL_PORT_ADDR(phyAddr) |
                                ENETC_PF_EMDIO_EMDIO_CTL_DEV_ADDR(regAddr);
    LLDP_EMDIO_HW->EMDIO_DATA = (uint32_t)data; /* starts the write */

    rc = s_emdio_wait_idle();
    if ((rc == kStatus_Success) &&
        ((LLDP_EMDIO_HW->EMDIO_CFG & ENETC_PF_EMDIO_EMDIO_CFG_ADDR_ERR_MASK) != 0U))
    {
        rc = kStatus_Fail;
    }
    if (rc != kStatus_Success)
    {
        s_mdio_note_fail('W', phyAddr, regAddr, (int)rc, LLDP_EMDIO_HW->EMDIO_CFG);
    }
    return rc;
}

static status_t s_mdio_read(uint8_t phyAddr, uint8_t regAddr, uint16_t *pData)
{
    status_t rc = s_emdio_wait_idle();

    if (rc != kStatus_Success)
    {
        return rc;
    }
    LLDP_EMDIO_HW->EMDIO_CFG &= ~ENETC_PF_EMDIO_EMDIO_CFG_ENC45_MASK;
    LLDP_EMDIO_HW->EMDIO_CTL  = ENETC_PF_EMDIO_EMDIO_CTL_READ_MASK |
                                ENETC_PF_EMDIO_EMDIO_CTL_PORT_ADDR(phyAddr) |
                                ENETC_PF_EMDIO_EMDIO_CTL_DEV_ADDR(regAddr);

    rc = s_emdio_wait_idle();
    if (rc != kStatus_Success)
    {
        s_mdio_note_fail('R', phyAddr, regAddr, (int)rc, LLDP_EMDIO_HW->EMDIO_CFG);
        return rc;
    }
    if ((LLDP_EMDIO_HW->EMDIO_CFG & (ENETC_PF_EMDIO_EMDIO_CFG_MDIO_RD_ER_MASK |
                                     ENETC_PF_EMDIO_EMDIO_CFG_ADDR_ERR_MASK)) != 0U)
    {
        s_mdio_note_fail('R', phyAddr, regAddr, (int)kStatus_Fail, LLDP_EMDIO_HW->EMDIO_CFG);
        return kStatus_Fail;
    }
    *pData = (uint16_t)LLDP_EMDIO_HW->EMDIO_DATA;
    return kStatus_Success;
}

/* ---------------------------------------------------------------------------
 * Init stages (each returns lldp_oshw_status_t)
 * ------------------------------------------------------------------------ */

/* Port MACs: base MAC with the last byte increased by the port number. */
/*
 * Base MAC address of this board.  With LLDP_BOARD_MAC_FROM_CHIP_ID the 16-byte
 * chip ID is folded (FNV-1a) into 5 bytes behind a locally administered, unicast
 * first byte, so every chip gets its own address.  The silicon-ID helper that
 * converts the ID to a MAC is not used: it keeps only 3 ID bytes, which are not
 * guaranteed to differ between chips.  Falls back to the fixed address if the ID
 * cannot be read.  The last byte has its low bits cleared so that adding the port
 * number does not carry into the next byte.
 */
static void s_base_mac(uint8_t mac[LLDP_BOARD_ETH_ALEN])
{
    static const uint8_t k_fixed[LLDP_BOARD_ETH_ALEN] = LLDP_BOARD_EP_MAC_BASE;

    (void)memcpy(mac, k_fixed, LLDP_BOARD_ETH_ALEN);
#if LLDP_BOARD_MAC_FROM_CHIP_ID
    {
        uint8_t  id[SILICONID_MAX_LENGTH];
        uint32_t id_len = (uint32_t)sizeof(id);
        uint32_t h      = 2166136261U;
        uint32_t h2     = 0x9E3779B9U;
        uint32_t i;

        if ((SILICONID_GetID(id, &id_len) == kStatus_Success) && (id_len >= 4U) &&
            (id_len <= sizeof(id)))
        {
            for (i = 0U; i < id_len; i++)
            {
                h  = (h ^ id[i]) * 16777619U;
                h2 = (h2 ^ id[id_len - 1U - i]) * 16777619U;
            }
            mac[0] = 0x02U; /* locally administered, unicast */
            mac[1] = (uint8_t)(h >> 24);
            mac[2] = (uint8_t)(h >> 16);
            mac[3] = (uint8_t)(h >> 8);
            mac[4] = (uint8_t)(h2 >> 8);
            mac[5] = (uint8_t)(h2 & 0xF8U); /* room for the port number (0..7) */
        }
    }
#endif
}

static void s_derive_port_macs(void)
{
    uint8_t base[LLDP_BOARD_ETH_ALEN];
    uint8_t p;

    s_base_mac(base);
    (void)memcpy(s_oshw.base_mac, base, LLDP_BOARD_ETH_ALEN);
    for (p = 0U; p < LLDP_BOARD_MAX_PORTS; p++)
    {
        (void)memcpy(s_oshw.port_mac[p], base, LLDP_BOARD_ETH_ALEN);
        s_oshw.port_mac[p][LLDP_BOARD_ETH_ALEN - 1U] =
            (uint8_t)(base[LLDP_BOARD_ETH_ALEN - 1U] + p);
    }
}

/* EMDIO controller: MDC clock derived from the NETC root clock. */
static int LLDP_MdioInit(void)
{
    netc_mdio_config_t cfg;
    status_t rc;

    (void)memset(&cfg, 0, sizeof(cfg));
    cfg.mdio.type         = kNETC_EMdio;
    cfg.srcClockHz        = LLDP_BOARD_NETC_CLK_HZ();
    cfg.isPreambleDisable = false;
    cfg.isNegativeDriven  = false;
    LLDP_LOG("NETC_MDIOInit LLDP_BOARD_NETC_CLK_HZ=%d", (int)LLDP_BOARD_NETC_CLK_HZ());


    rc = NETC_MDIOInit(&s_oshw.emdio, &cfg);
    if (rc != kStatus_Success)
    {
        LLDP_LOG("NETC_MDIOInit rc=%d", (int)rc);
        return LLDP_OSHW_ERR_MDIO;
    }
    rc = s_emdio_wait_idle();
    if (rc != kStatus_Success)
    {
        LLDP_LOG("EMDIO busy after init rc=%d", (int)rc);
        return LLDP_OSHW_ERR_TIMEOUT;
    }
    return LLDP_OSHW_OK;
}

/* PHY_Init() is retried: the PHY may not be ready right after the NETC reset. */
#define LLDP_PHY_INIT_TRIES     (4U)
#define LLDP_PHY_INIT_RETRY_US  (200000U)

/* true when something that looks like a PHY answers at addr (ID registers are
 * neither all-zero nor all-one). */
static bool LLDP_PhyPresent(uint8_t addr)
{
    uint16_t id1 = 0U;
    uint16_t id2 = 0U;

    if ((s_mdio_read(addr, 2U, &id1) != kStatus_Success) ||
        (s_mdio_read(addr, 3U, &id2) != kStatus_Success))
    {
        return false;
    }
    return (id1 != 0x0000U) && (id1 != 0xFFFFU) && (id2 != 0x0000U) && (id2 != 0xFFFFU);
}

static int LLDP_PhyInitPort(uint8_t port, uint8_t addr)
{
    phy_config_t cfg;
    unsigned     attempt;

    s_oshw.phy_res[port].write = s_mdio_write;
    s_oshw.phy_res[port].read  = s_mdio_read;

    (void)memset(&cfg, 0, sizeof(cfg));
    cfg.phyAddr   = addr;
    cfg.autoNeg   = true;
    cfg.speed     = kPHY_Speed1000M;
    cfg.duplex    = kPHY_FullDuplex;
    cfg.enableEEE = false;
    cfg.ops       = LLDP_BOARD_PHY_OPS;
    cfg.resource  = &s_oshw.phy_res[port];

    for (attempt = 1U; attempt <= LLDP_PHY_INIT_TRIES; attempt++)
    {
        status_t rc = PHY_Init(&s_oshw.phy[port], &cfg);

        if (rc == kStatus_Success)
        {
            return LLDP_OSHW_OK;
        }
        LLDP_TRACE("PHY_Init port %u (addr 0x%02x) try %u/%u rc=%d", (unsigned)port,
                   (unsigned)addr, attempt, (unsigned)LLDP_PHY_INIT_TRIES, (int)rc);
        if (attempt < LLDP_PHY_INIT_TRIES)
        {
            SDK_DelayAtLeastUs(LLDP_PHY_INIT_RETRY_US, SystemCoreClock);
        }
    }

    /* PHY_Init() stores address, resource and ops in the handle first, so link and
     * speed queries still work.  Which PHY registers it wrote before failing is
     * not known: continue only if the PHY answers, and say so. */
    if (!LLDP_PhyPresent(addr))
    {
        LLDP_LOG("PHY_Init port %u (addr 0x%02x) failed, no PHY answers", (unsigned)port, (unsigned)addr);
        return LLDP_OSHW_ERR_PHY;
    }
    LLDP_LOG("WARNING: PHY_Init port %u (addr 0x%02x) failed %u times, continuing without it",
             (unsigned)port, (unsigned)addr, (unsigned)LLDP_PHY_INIT_TRIES);
    return LLDP_OSHW_OK;
}


/* One PHY per active port, auto-negotiation 1000M full duplex. */
static int LLDP_PhyInit(void)
{
    static const uint8_t k_phy_addr[LLDP_BOARD_MAX_PORTS] = LLDP_BOARD_PHY_ADDR_TABLE;
    uint8_t p;

    for (p = 0U; p < LLDP_BOARD_MAX_PORTS; p++)
    {
        int rc;
        if (!s_port_active(p))
        {
            continue;
        }

        rc = LLDP_PhyInitPort(p, k_phy_addr[p]);
        if (rc != LLDP_OSHW_OK)
        {
            return rc;
        }
    }
    return LLDP_OSHW_OK;
}

/* The IERB must be locked before SWT_Init()/EP_Init(): the lock triggers a
 * NETC warm reset which sets read-only capability registers (SMCAPR). */
static inline void LLDP_IerbLock(void)
{
    if (!NETC_IERBIsLockOver())
    {
        (void)NETC_IERBLock();
        while (!NETC_IERBIsLockOver())
        {
        }
    }
    SDK_DelayAtLeastUs(LLDP_BOARD_IERB_SETTLE_US, SystemCoreClock);
}

/* Switch: external ports in RGMII mode, IPF enabled on the used ports. */
static inline int LLDP_SWT_Init(void)
{
    status_t rc;
    uint8_t  p;

    rc = SWT_GetDefaultConfig(&s_oshw.swt_cfg);
    if (rc != kStatus_Success)
    {
        return LLDP_OSHW_ERR_SWT;
    }

    for (p = 0U; p < LLDP_BOARD_MAX_PORTS; p++)
    {
        s_oshw.swt_cfg.ports[p].enTxRx = s_port_active(p);
        if (!s_port_active(p))
        {
            continue;
        }
        s_oshw.swt_cfg.ports[p].ethMac.miiMode                  = LLDP_BOARD_MII_MODE;
        s_oshw.swt_cfg.ports[p].ethMac.miiSpeed                 = LLDP_BOARD_MII_SPEED;
        s_oshw.swt_cfg.ports[p].ethMac.miiDuplex                = LLDP_BOARD_MII_DUPLEX;
        s_oshw.swt_cfg.ports[p].commonCfg.ipfCfg.enIPFTable     = true;
    }

#if LLDP_OSHW_USE_FDB
    /* LLDP frames are matched by destination MAC in the FDB.  Use one fixed
     * filtering ID for all frames that miss the VLAN filter table. */
    s_oshw.swt_cfg.bridgeCfg.dVFCfg.enUseFilterID = true;
    s_oshw.swt_cfg.bridgeCfg.dVFCfg.filterID      = LLDP_OSHW_FDB_FID;
#endif

    s_oshw.swt_cfg.switchIdx = 0U;
    s_oshw.swt_cfg.bridgeCfg.dVFCfg.portMembership =
        (1U << LLDP_BOARD_MGMT_PORT) | LLDP_BOARD_PORT_BITMAP;
    s_oshw.swt_cfg.cmdRingUse            = 1U;
    s_oshw.swt_cfg.cmdBdrCfg[0].bdBase   = s_swt_cmd_bd;
    s_oshw.swt_cfg.cmdBdrCfg[0].bdLength = LLDP_BOARD_CMDBD_NUM;

    LLDP_IerbLock();

    rc = SWT_Init(&s_oshw.swt, &s_oshw.swt_cfg);
    if (rc != kStatus_Success)
    {
        LLDP_LOG("SWT_Init rc=%d", (int)rc);
        return LLDP_OSHW_ERR_SWT;
    }
    return LLDP_OSHW_OK;
}

/*
 * Management endpoint (ENETC1 PSI0 = switch management pseudo port).
 *   TX ring 0 : reconfigured as management TX ring by LLDP_SWTTxRXConfig()
 *   RX ring 0 : receives the frames redirected by the IPF rule
 * The command ring must not be shared with the switch.
 */
static inline int LLDP_EP_Init(void)
{
    status_t rc;
    uint32_t i;

    (void)EP_GetDefaultConfig(&s_oshw.ep_cfg);
    s_oshw.ep_cfg.si                    = kNETC_ENETC1PSI0;
    s_oshw.ep_cfg.siConfig.txRingUse    = 1U;
    s_oshw.ep_cfg.siConfig.rxRingUse    = 1U;
    s_oshw.ep_cfg.cmdBdrConfig.bdBase   = s_ep_cmd_bd;
    s_oshw.ep_cfg.cmdBdrConfig.bdLength = LLDP_BOARD_CMDBD_NUM;

    (void)memset(&s_oshw.ep_bdr_cfg, 0, sizeof(s_oshw.ep_bdr_cfg));
    (void)memset(&s_oshw.ep_tx_bdr_cfg, 0, sizeof(s_oshw.ep_tx_bdr_cfg));
    (void)memset(&s_oshw.ep_rx_bdr_cfg, 0, sizeof(s_oshw.ep_rx_bdr_cfg));

    s_oshw.ep_tx_bdr_cfg.bdArray    = s_tx_bd;
    s_oshw.ep_tx_bdr_cfg.dirtyArray = s_oshw.tx_dirty;
    s_oshw.ep_tx_bdr_cfg.len        = LLDP_BOARD_TXBD_NUM;

    for (i = 0U; i < LLDP_BOARD_RXBD_NUM; i++)
    {
        s_oshw.rx_buff_addr[i] = (uint64_t)(uintptr_t)&s_rx_buff[i][0];
    }
    s_oshw.ep_rx_bdr_cfg.bdArray       = s_rx_bd;
    s_oshw.ep_rx_bdr_cfg.len           = LLDP_BOARD_RXBD_NUM;
    s_oshw.ep_rx_bdr_cfg.buffAddrArray = s_oshw.rx_buff_addr;
    s_oshw.ep_rx_bdr_cfg.buffSize      = LLDP_BOARD_RX_BUFF_SIZE;

    s_oshw.ep_bdr_cfg.txBdrConfig = &s_oshw.ep_tx_bdr_cfg;
    s_oshw.ep_bdr_cfg.rxBdrConfig = &s_oshw.ep_rx_bdr_cfg;

    rc = EP_Init(&s_oshw.ep, s_oshw.base_mac, &s_oshw.ep_cfg,
                 &s_oshw.ep_bdr_cfg);
    if (rc != kStatus_Success)
    {
        LLDP_LOG("EP_Init rc=%d", (int)rc);
        return LLDP_OSHW_ERR_EP;
    }
    return LLDP_OSHW_OK;
}

/*
 * Management TX ring on the switch.  RX uses ring 0 of the endpoint
 * (enUseMgmtRxBdRing = false) with a copy based receive path (no zero copy).
 * No TX reclaim callback: finished descriptors are recycled by
 * SWT_ReclaimTxDescriptor() in lldp_oshw_tx().
 */
static inline int LLDP_SWTTxRXConfig(void)
{
    status_t rc;

    (void)memset(&s_oshw.xfer_cfg, 0, sizeof(s_oshw.xfer_cfg));
    s_oshw.xfer_cfg.enUseMgmtTxBdRing         = true;
    s_oshw.xfer_cfg.enUseMgmtRxBdRing         = false;
    s_oshw.xfer_cfg.mgmtTxBdrConfig.bdArray   = s_tx_bd;
    s_oshw.xfer_cfg.mgmtTxBdrConfig.len       = LLDP_BOARD_TXBD_NUM;
    s_oshw.xfer_cfg.mgmtTxBdrConfig.dirtyArray = s_oshw.tx_dirty;
    s_oshw.xfer_cfg.rxZeroCopy                = false;
    s_oshw.xfer_cfg.rxCacheMaintain           = true;
    s_oshw.xfer_cfg.txCacheMaintain           = true;

    rc = SWT_ManagementTxRxConfig(&s_oshw.swt, &s_oshw.ep, &s_oshw.xfer_cfg);
    if (rc != kStatus_Success)
    {
        LLDP_LOG("SWT_ManagementTxRxConfig rc=%d", (int)rc);
        return LLDP_OSHW_ERR_RING;
    }
    return LLDP_OSHW_OK;
}

#if LLDP_OSHW_USE_FDB
static int LLDP_FdbInit(void)
{
    static const uint8_t k_da[3][LLDP_BOARD_ETH_ALEN] = {
        {0x01, 0x80, 0xC2, 0x00, 0x00, 0x0E},
        {0x01, 0x80, 0xC2, 0x00, 0x00, 0x03},
        {0x01, 0x80, 0xC2, 0x00, 0x00, 0x00},
    };
    netc_tb_fdb_config_t fdb;
    uint32_t entry_id;
    unsigned i;

    for (i = 0U; i < (sizeof(k_da) / sizeof(k_da[0])); i++)
    {
        status_t rc;

        (void)memset(&fdb, 0, sizeof(fdb));
        (void)memcpy(fdb.keye.macAddr, k_da[i], LLDP_BOARD_ETH_ALEN);
        fdb.keye.fid       = LLDP_OSHW_FDB_FID;
        fdb.cfge.portBitmap = (1U << LLDP_BOARD_MGMT_PORT);
        fdb.cfge.dynamic    = 0U; /* static: must not age out */

        entry_id = 0xFFFFFFFFU;
        rc = SWT_BridgeAddFDBTableEntry(&s_oshw.swt, &fdb, &entry_id);
        if ((rc != kStatus_Success) || (entry_id == 0xFFFFFFFFU))
        {
            LLDP_LOG("FDB entry %u rc=%d", i, (int)rc);
            return LLDP_OSHW_ERR_IPF;
        }
        LLDP_TRACE("FDB entry %u id %u", i, (unsigned)entry_id);
    }
    return LLDP_OSHW_OK;
}
#else
/*
 * Ingress port filter: redirect LLDP frames (EtherType 0x88CC) of every used
 * port to the management endpoint.  A non-zero host reason is required.
 */
static int LLDP_IpfInit(void)
{
    netc_tb_ipf_config_t ipf;
    uint32_t entry_id;
    uint8_t  p;

    for (p = 0U; p < LLDP_BOARD_MAX_PORTS; p++)
    {
        status_t rc;

        if (!s_port_active(p))
        {
            continue;
        }

        (void)memset(&ipf, 0, sizeof(ipf));
        ipf.keye.srcPort                = p;
        ipf.keye.srcPortMask            = LLDP_BOARD_PORT_BITMAP;
        ipf.keye.frameAttr.ethernet     = 1U;
        ipf.keye.frameAttrMask          = (uint16_t)kNETC_IPFEthernetMask;
        ipf.keye.etherType              = LLDP_BOARD_ETHERTYPE_LLDP;
        ipf.keye.etherTypeMask          = 0xFFFFU;
        ipf.cfge.fltfa                  = kNETC_IPFRedirectToMgmtPort;
        ipf.cfge.flta                   = kNETC_IPFNoAction;
        ipf.cfge.hr                     = kNETC_SoftwareDefHR0;

        entry_id = 0U;
        rc = SWT_RxIPFAddTableEntry(&s_oshw.swt, &ipf, &entry_id);
        if (rc != kStatus_Success)
        {
            LLDP_LOG("IPF rule port %u rc=%d", (unsigned)p, (int)rc);
            return LLDP_OSHW_ERR_IPF;
        }
        LLDP_TRACE("IPF rule port %u entry %u", (unsigned)p, (unsigned)entry_id);
    }
    return LLDP_OSHW_OK;
}
#endif /* LLDP_OSHW_USE_FDB */

/*
 * Wait for the link after PHY_Init() started auto-negotiation.  All active
 * ports are polled together, so the wait is at most LLDP_BOARD_LINK_WAIT_MS in
 * total, and it ends as soon as every port is up.  A port that stays down (no
 * cable) is not an error: the PAL reports the link change later.
 */
static void LLDP_PhyWaitLink(void)
{
    uint32_t waited_ms = 0U;
    bool     all_up;
    uint8_t  p;

    do
    {
        all_up = true;
        for (p = 0U; p < LLDP_BOARD_MAX_PORTS; p++)
        {
            bool link = false;

            if (!s_port_active(p))
            {
                continue;
            }
            (void)PHY_GetLinkStatus(&s_oshw.phy[p], &link);
            if (!link)
            {
                all_up = false;
            }
        }
        if (all_up || (waited_ms >= LLDP_BOARD_LINK_WAIT_MS))
        {
            break;
        }
        SDK_DelayAtLeastUs(LLDP_BOARD_LINK_POLL_MS * 1000U, SystemCoreClock);
        waited_ms += LLDP_BOARD_LINK_POLL_MS;
    } while (true);

#if LLDP_DBG_SUPPORT
    for (p = 0U; p < LLDP_BOARD_MAX_PORTS; p++)
    {
        uint16_t     id1 = 0U;
        uint16_t     id2 = 0U;
        uint16_t     bmsr = 0U;
        bool         link = false;
        phy_speed_t  speed = kPHY_Speed10M;
        phy_duplex_t duplex = kPHY_HalfDuplex;

        if (!s_port_active(p))
        {
            continue;
        }
        (void)PHY_Read(&s_oshw.phy[p], 1U, &bmsr);
        (void)PHY_GetLinkStatus(&s_oshw.phy[p], &link);
        (void)PHY_GetLinkSpeedDuplex(&s_oshw.phy[p], &speed, &duplex);
        (void)PHY_Read(&s_oshw.phy[p], 2U, &id1);
        (void)PHY_Read(&s_oshw.phy[p], 3U, &id2);
        LLDP_TRACE("port %u BMSR=0x%04x link=%u speed=%u duplex=%u id=0x%04x%04x (waited %u ms)",
                   (unsigned)p, (unsigned)bmsr, (unsigned)link, (unsigned)speed,
                   (unsigned)duplex, (unsigned)id1, (unsigned)id2, (unsigned)waited_ms);
    }
#endif
}

/* ---------------------------------------------------------------------------
 * Public API
 * ------------------------------------------------------------------------ */
int lldp_oshw_init(void)
{
    (void)memset(&s_oshw, 0, sizeof(s_oshw));
    s_derive_port_macs();

    LLDP_STAGE("MDIO",            LLDP_MdioInit());
    LLDP_STAGE("PHY",             LLDP_PhyInit());
    LLDP_STAGE("Switch",          LLDP_SWT_Init());
    LLDP_STAGE("Endpoint",        LLDP_EP_Init());
    LLDP_STAGE("Management ring", LLDP_SWTTxRXConfig());
#if LLDP_OSHW_USE_FDB
    LLDP_STAGE("FDB",             LLDP_FdbInit());
#else
    LLDP_STAGE("Ingress filter",  LLDP_IpfInit());
#endif
    LLDP_PhyWaitLink();

    s_oshw.initialised = true;
    return LLDP_OSHW_OK;
}

int lldp_oshw_deinit(void)
{
    if (s_oshw.initialised)
    {
        (void)EP_Deinit(&s_oshw.ep);
        (void)SWT_Deinit(&s_oshw.swt);
        s_oshw.initialised = false;
    }
    return LLDP_OSHW_OK;
}

int lldp_oshw_tx(uint8_t port_idx, const uint8_t *frame_buf, uint16_t frame_len)
{
    netc_frame_struct_t  frame;
    netc_buffer_struct_t buf;
    swt_mgmt_tx_arg_t    tx_arg;
    uint8_t             *dma_buf;
    uintptr_t            start;
    uintptr_t            end;
    status_t             rc;

    if (!s_oshw.initialised)
    {
        return LLDP_OSHW_ERR_NOT_INIT;
    }
    if ((frame_buf == NULL) || (frame_len < LLDP_BOARD_MIN_TX_LEN) ||
        (frame_len > LLDP_BOARD_MAX_FRAME_LEN))
    {
        return LLDP_OSHW_ERR_ARG;
    }
    if (!s_port_active(port_idx))
    {
        return LLDP_OSHW_ERR_PORT;
    }

    /* Copy to a buffer that stays valid until the DMA has read it. */
    dma_buf = s_tx_buf[s_oshw.tx_slot];
    s_oshw.tx_slot = (uint8_t)((s_oshw.tx_slot + 1U) % LLDP_BOARD_TXBD_NUM);
    (void)memcpy(dma_buf, frame_buf, frame_len);

    start = (uintptr_t)dma_buf;
    end   = (start + frame_len + LLDP_BOARD_CACHE_LINE - 1U) &
            ~((uintptr_t)LLDP_BOARD_CACHE_LINE - 1U);
    DCACHE_CleanByRange((uint32_t)start, (uint32_t)(end - start));

    /* Free the descriptors the hardware has already sent. */
    SWT_ReclaimTxDescriptor(&s_oshw.swt, false, 0U);

    buf.buffer = dma_buf;
    buf.length = frame_len;
    (void)memset(&frame, 0, sizeof(frame));
    frame.buffArray = &buf;
    frame.length    = 1U; /* number of buffers */

    (void)memset(&tx_arg, 0, sizeof(tx_arg));
    tx_arg.ring = 0U;

    /* Direct switch enqueue: the management tag selects the egress port. */
    rc = SWT_SendFrame(&s_oshw.swt, tx_arg, (netc_hw_port_idx_t)port_idx, false,
                       &frame, (void *)(uintptr_t)port_idx, NULL);
#if defined(LLDP_DBG_SUPPORT) && (LLDP_DBG_SUPPORT != 0)
    lldp_oshw_dump_statistics(port_idx);
#endif
    if (rc == kStatus_Success)
    {
        LLDP_TRACE("TX port %u len %u", (unsigned)port_idx, (unsigned)frame_len);
        return LLDP_OSHW_OK;
    }
    if (rc == kStatus_Busy)
    {
        return LLDP_OSHW_ERR_TX_BUSY;
    }
    LLDP_LOG("SWT_SendFrame port %u rc=%d", (unsigned)port_idx, (int)rc);
    return LLDP_OSHW_ERR_TX;
}

int lldp_oshw_rx_poll(lldp_oshw_rx_cb_t rx_cb, void *user_data)
{
    netc_frame_attr_t attr;
    uint32_t frame_len;
    status_t rc;
    unsigned handled = 0U;
    bool     error   = false;
    unsigned n;

    if (!s_oshw.initialised)
    {
        return LLDP_OSHW_ERR_NOT_INIT;
    }
    if (rx_cb == NULL)
    {
        return LLDP_OSHW_ERR_ARG;
    }

    for (n = 0U; n < LLDP_OSHW_RX_BURST; n++)
    {
        frame_len = 0U;
        rc = SWT_GetRxFrameSize(&s_oshw.swt, &frame_len);
        if (rc == kStatus_NETC_RxFrameEmpty)
        {
            break;
        }

        /* Frames with a zero host reason are valid too (flooded frames). */
        if (((rc != kStatus_Success) && (rc != kStatus_NETC_RxHRZeroFrame)) ||
            (frame_len == 0U) || (frame_len > sizeof(s_rx_frame)))
        {
            (void)SWT_ReceiveFrameCopy(&s_oshw.swt, NULL, 1U, NULL); /* drop */
            error = true;
            continue;
        }

        (void)memset(&attr, 0, sizeof(attr));
        rc = SWT_ReceiveFrameCopy(&s_oshw.swt, s_rx_frame, frame_len, &attr);
        if (rc != kStatus_Success)
        {
            continue;
        }

        /* Only LLDP frames of a used port are of interest. */
        if ((frame_len < LLDP_BOARD_MIN_FRAME_LEN) ||
            (s_rx_frame[12] != (uint8_t)(LLDP_BOARD_ETHERTYPE_LLDP >> 8)) ||
            (s_rx_frame[13] != (uint8_t)(LLDP_BOARD_ETHERTYPE_LLDP & 0xFFU)) ||
            !s_port_active(attr.srcPort))
        {
            continue;
        }

        LLDP_TRACE("RX port %u len %u", (unsigned)attr.srcPort, (unsigned)frame_len);
        rx_cb(attr.srcPort, s_rx_frame, (uint16_t)frame_len, user_data);
        handled++;
    }

    if (handled > 0U)
    {
        return LLDP_OSHW_OK;
    }
    return error ? LLDP_OSHW_ERR_RX : LLDP_OSHW_NO_FRAME;
}

uint8_t lldp_oshw_port_count(void)
{
    return (uint8_t)LLDP_BOARD_ACTIVE_PORTS;
}

int lldp_oshw_get_port_info(uint8_t port_idx, lldp_oshw_port_info_t *info)
{
    bool link_up = false;

    if (info == NULL)
    {
        return LLDP_OSHW_ERR_ARG;
    }
    if (!s_port_active(port_idx))
    {
        return LLDP_OSHW_ERR_PORT;
    }

    info->port_idx = port_idx;
    (void)snprintf(info->if_name, sizeof(info->if_name), LLDP_BOARD_IFNAME_FMT,
                   (unsigned)port_idx);
    (void)snprintf(info->descr, sizeof(info->descr), LLDP_BOARD_PORT_DESCR_FMT,
                   (unsigned)port_idx);
    (void)memcpy(info->mac_addr, s_oshw.port_mac[port_idx], LLDP_BOARD_ETH_ALEN);

    if (s_oshw.initialised && (s_oshw.phy[port_idx].ops != NULL))
    {
        (void)PHY_GetLinkStatus(&s_oshw.phy[port_idx], &link_up);
    }
    info->link_up = link_up;
    return LLDP_OSHW_OK;
}

/* ---------------------------------------------------------------------------
 * Debug helpers (LLDP_DBG_SUPPORT only)
 * ------------------------------------------------------------------------ */
#if LLDP_DBG_SUPPORT

/* Read the ID registers (2, 3) of all 32 MDIO addresses. */
void lldp_oshw_dump_phy_scan(void)
{
    uint16_t id1;
    uint16_t id2;
    uint8_t  addr;

    for (addr = 0U; addr < 32U; addr++)
    {
        status_t rc1 = s_mdio_read(addr, 2U, &id1);
        status_t rc2 = s_mdio_read(addr, 3U, &id2);

        PRINTF("PHY addr %2u: rc=%d/%d id=0x%04x%04x\r\n", (unsigned)addr, (int)rc1,
               (int)rc2, (unsigned)id1, (unsigned)id2);
    }
}

#if defined(LLDP_DBG_SUPPORT) && (LLDP_DBG_SUPPORT != 0)
/* NETC MAC counters of one switch port (express MAC). */
void lldp_oshw_dump_statistics(uint8_t port_idx)
{
    netc_port_phy_mac_traffic_statistic_t tx;
    netc_port_phy_mac_traffic_statistic_t rx;
    netc_port_phy_mac_discard_statistic_t drop;

    if (!s_oshw.initialised || !s_port_active(port_idx))
    {
        return;
    }
    (void)memset(&tx, 0, sizeof(tx));
    (void)memset(&rx, 0, sizeof(rx));
    (void)memset(&drop, 0, sizeof(drop));

    NETC_PortGetPhyMacTxStatistic(s_oshw.swt.hw.ports[port_idx].eth, kNETC_ExpressMAC, &tx);
    NETC_PortGetPhyMacRxStatistic(s_oshw.swt.hw.ports[port_idx].eth, kNETC_ExpressMAC, &rx);
    NETC_PortGetPhyMacDiscardStatistic(s_oshw.swt.hw.ports[port_idx].eth, kNETC_ExpressMAC, &drop);

    PRINTF("P%u TX pkt=%lu valid=%lu mc=%lu bc=%lu\r\n", (unsigned)port_idx,
           (unsigned long)tx.totalPacket, (unsigned long)tx.validFrame,
           (unsigned long)tx.multicastFrame, (unsigned long)tx.boradcastFrame);
    PRINTF("P%u RX pkt=%lu valid=%lu mc=%lu bc=%lu\r\n", (unsigned)port_idx,
           (unsigned long)rx.totalPacket, (unsigned long)rx.validFrame,
           (unsigned long)rx.multicastFrame, (unsigned long)rx.boradcastFrame);
    PRINTF("P%u ERR rx=%lu fcs=%lu undersize=%lu oversize=%lu discard=%lu txfcs=%lu\r\n",
           (unsigned)port_idx, (unsigned long)drop.rxError, (unsigned long)drop.rxErrorFCS,
           (unsigned long)drop.rxUndersized, (unsigned long)drop.rxOversized,
           (unsigned long)drop.rxDiscard, (unsigned long)drop.txErrorFCS);
}
#endif
#endif /* LLDP_DBG_SUPPORT */
