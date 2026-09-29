/*
 * Copyright 2024-2025 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/*${header:start}*/
#include "fsl_debug_console.h"
#include "pin_mux.h"
#include "clock_config.h"
#include "board.h"
#include "app.h"
/*${header:end}*/

/*${macro:start}*/
/*!< PHY reset pins. */
#define EXAMPLE_EP0_PORT_PHY_RESET_PIN  RGPIO4, 13
#define EXAMPLE_SWT_PORT0_PHY_RESET_PIN RGPIO4, 25
#define EXAMPLE_SWT_PORT1_PHY_RESET_PIN RGPIO6, 13
#define EXAMPLE_SWT_PORT2_PHY_RESET_PIN RGPIO4, 28
#define EXAMPLE_SWT_PORT3_PHY_RESET_PIN RGPIO6, 15

#define PHY_PAGE_SELECT_REG 0x1FU /*!< The PHY page select register. */
#define NETC_SWT_MGMT_BD_NUM      8U
#define EXAMPLE_FRAME_FID         1U
#define SOEM_PRI_PORT   0
#define SOEM_RED_PORT   1
/*${macro:end}*/

/*******************************************************************************
 * Prototypes
 ******************************************************************************/
/* Rx buffer memeory type. */
typedef uint8_t rx_buffer_t[EXAMPLE_EP_RXBUFF_SIZE_ALIGN];

/*******************************************************************************
 * Variables
 ******************************************************************************/
/*${variable:start}*/

/* PHY operation. */
static netc_mdio_handle_t s_emdio_handle;
static phy_rtl8211f_resource_t s_phy_resource[5];
static phy_handle_t s_phy_handle[5];

/* ENTC Switch is enabled */
#ifdef NETC_SWT_ENABLED
static swt_config_t g_swt_config;
static swt_transfer_config_t swtTxRxConfig;
AT_NONCACHEABLE_SECTION_ALIGN(static netc_tx_bd_t g_mgmtTxBuffDescrip[NETC_SWT_MGMT_BD_NUM], EXAMPLE_EP_BD_ALIGN);
AT_NONCACHEABLE_SECTION_ALIGN(static netc_cmd_bd_t g_cmdBuffDescrip[NETC_SWT_MGMT_BD_NUM], EXAMPLE_EP_BD_ALIGN);
static netc_tx_frame_info_t g_mgmtTxDirty[NETC_SWT_MGMT_BD_NUM];
static ep_handle_t g_ep1_handle;
static swt_handle_t g_swt_handle;
static swt_config_t g_swt_config;
static swt_transfer_config_t swtTxRxConfig;
#endif

#ifdef NETC_EP0_ENABLED
static ep_handle_t g_ep0_handle;
#endif

#ifdef SOEM_PRIMARY_PORT
#if (SOEM_PRIMARY_PORT == NETC_EP0_PORT)
struct netc_ep_if_port if_pri_port = {
    .g_ep_handle    = &g_ep0_handle,
    .s_emdio_handle = &s_emdio_handle,
    .phy_handle     = &s_phy_handle[SOEM_PRIMARY_PORT],
};
#else
struct netc_swt_if_port if_pri_port = {
    .g_ep_handle    = &g_ep1_handle,
    .s_emdio_handle = &s_emdio_handle,
    .phy_handle     = &s_phy_handle[SOEM_PRIMARY_PORT],
    .g_swt_handle = &g_swt_handle,
};

#endif
#endif

#ifdef SOEM_SECONDARY_PORT
#if (SOEM_SECONDARY_PORT == NETC_EP0_PORT)
struct netc_ep_if_port if_red_port = {
    .g_ep_handle    = &g_ep0_handle,
    .s_emdio_handle = &s_emdio_handle,
    .phy_handle     = &s_phy_handle[SOEM_SECONDARY_PORT],
};
#else
struct netc_swt_if_port if_red_port = {
    .g_ep_handle    = &g_ep1_handle,
    .s_emdio_handle = &s_emdio_handle,
    .phy_handle     = &s_phy_handle[SOEM_SECONDARY_PORT],
    .g_swt_handle = &g_swt_handle,
};
#endif
#endif

/* Buffer descriptor resource. */
AT_NONCACHEABLE_SECTION_ALIGN(static netc_rx_bd_t g_rxBuffDescrip[SOEM_PORT_NUM][NETC_RXBD_NUM],
                              EXAMPLE_EP_BD_ALIGN);

AT_NONCACHEABLE_SECTION_ALIGN(static rx_buffer_t g_rxDataBuff[SOEM_PORT_NUM][NETC_RXBD_NUM],
                              EXAMPLE_EP_BUFF_SIZE_ALIGN);

AT_NONCACHEABLE_SECTION_ALIGN(static netc_tx_bd_t g_txBuffDescrip[SOEM_PORT_NUM][NETC_RXBD_NUM],
                              EXAMPLE_EP_BD_ALIGN);
AT_NONCACHEABLE_SECTION_ALIGN(static uint8_t g_txFrame[SOEM_PORT_NUM][EXAMPLE_EP_TXBUFF_SIZE],
                              EXAMPLE_EP_BUFF_SIZE_ALIGN);
static netc_tx_frame_info_t g_txDirty[SOEM_PORT_NUM][NETC_RXBD_NUM];

static uint64_t rxBuffAddrArray[SOEM_PORT_NUM][NETC_RXBD_NUM];

volatile uint64_t system_time_nsec = 0;
uint32_t system_time_cycle_nsec = 0;
uint32_t system_time_granularity_nsec = 0;
/*${variable:end}*/

/*${function:start}*/
status_t NETC_MDIO_Init(void)
{
    status_t result = kStatus_Success;

    netc_mdio_config_t mdioConfig = {
        .isPreambleDisable = false,
        .isNegativeDriven  = false,
        .srcClockHz        = NETC_CLK_FREQ,
    };

    mdioConfig.mdio.type = kNETC_EMdio;
    result               = NETC_MDIOInit(&s_emdio_handle, &mdioConfig);
    if (result != kStatus_Success)
    {
        return result;
    }

    return result;
}

static status_t NETC_EMDIOWrite(uint8_t phyAddr, uint8_t regAddr, uint16_t data)
{
    return NETC_MDIOWrite(&s_emdio_handle, phyAddr, regAddr, data);
}

static status_t NETC_EMDIORead(uint8_t phyAddr, uint8_t regAddr, uint16_t *pData)
{
    return NETC_MDIORead(&s_emdio_handle, phyAddr, regAddr, pData);
}

static status_t NETC_Phy8201SetUp(phy_handle_t *handle)
{
    status_t result;
    uint16_t data;

    result = PHY_Write(handle, PHY_PAGE_SELECT_REG, 7);
    if (result != kStatus_Success)
    {
        return result;
    }
    result = PHY_Read(handle, 16, &data);
    if (result != kStatus_Success)
    {
        return result;
    }

    /* CRS/DV pin is RXDV signal. */
    data |= (1U << 2);
    result = PHY_Write(handle, 16, data);
    if (result != kStatus_Success)
    {
        return result;
    }

    result = PHY_Write(handle, PHY_PAGE_SELECT_REG, 0);

    return result;
}

static status_t NETC_PHY_SetPort(uint32_t port, phy_config_t *phyConfig)
{
    status_t result = kStatus_Success;

    s_phy_resource[port].write = NETC_EMDIOWrite;
    s_phy_resource[port].read  = NETC_EMDIORead;

    result = PHY_Init(&s_phy_handle[port], phyConfig);

    return result;
}

void NETC_PHY_Reset(void)
{
    /* Reset all PHYs even some are not used in case unstable status has effect on other PHYs. */
    /* Reset PHY8201 for ETH4(EP), ETH0(Switch port0). Power on 150ms, reset 10ms, wait 150ms. */
    /* Reset PHY8211 for ETH1(Switch port1), ETH2(Switch port2), ETH3(Switch port3). Reset 10ms, wait 30ms. */
    RGPIO_PinWrite(EXAMPLE_EP0_PORT_PHY_RESET_PIN, 0);
    RGPIO_PinWrite(EXAMPLE_SWT_PORT0_PHY_RESET_PIN, 0);
    RGPIO_PinWrite(EXAMPLE_SWT_PORT1_PHY_RESET_PIN, 0);
    RGPIO_PinWrite(EXAMPLE_SWT_PORT2_PHY_RESET_PIN, 0);
    RGPIO_PinWrite(EXAMPLE_SWT_PORT3_PHY_RESET_PIN, 0);
    SDK_DelayAtLeastUs(10000, CLOCK_GetFreq(kCLOCK_CpuClk));
    RGPIO_PinWrite(EXAMPLE_EP0_PORT_PHY_RESET_PIN, 1);
    RGPIO_PinWrite(EXAMPLE_SWT_PORT0_PHY_RESET_PIN, 1);
    RGPIO_PinWrite(EXAMPLE_SWT_PORT1_PHY_RESET_PIN, 1);
    RGPIO_PinWrite(EXAMPLE_SWT_PORT2_PHY_RESET_PIN, 1);
    RGPIO_PinWrite(EXAMPLE_SWT_PORT3_PHY_RESET_PIN, 1);
    SDK_DelayAtLeastUs(150000, CLOCK_GetFreq(kCLOCK_CpuClk));
}

status_t NETC_PHY_Init(void)
{
    status_t result            = kStatus_Success;

    phy_config_t phy8211Config = {
        .autoNeg   = true,
        .speed     = kPHY_Speed1000M,
        .duplex    = kPHY_FullDuplex,
        .enableEEE = false,
        .ops       = &phyrtl8211f_ops,
    };

    phy_config_t phy8201Config = {
        .autoNeg   = true,
        .speed     = kPHY_Speed100M,
        .duplex    = kPHY_FullDuplex,
        .enableEEE = false,
        .ops       = &phyrtl8201_ops,
    };

    NETC_PHY_Reset();
    (void)phy8211Config;

#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT == NETC_EP0_PORT)) || \
    (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT == NETC_EP0_PORT))
    /* Initialize PHY for EP. */
    phy8201Config.resource = &s_phy_resource[NETC_EP0_PORT];
    phy8201Config.phyAddr  = BOARD_EP0_PHY_ADDR;
    result                 = NETC_PHY_SetPort(NETC_EP0_PORT, &phy8201Config);
    if (result != kStatus_Success)
    {
        return result;
    }
    result = NETC_Phy8201SetUp(&s_phy_handle[NETC_EP0_PORT]);
    if (result != kStatus_Success)
    {
        return result;
    }
#endif

#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT == NETC_SWT_PORT0)) || \
    (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT == NETC_SWT_PORT0))
    /* Initialize PHY for switch port0. */
    phy8201Config.resource = &s_phy_resource[NETC_SWT_PORT0];
    phy8201Config.phyAddr  = BOARD_SWT_PORT0_PHY_ADDR;
    result                 = NETC_PHY_SetPort(NETC_SWT_PORT0, &phy8201Config);
    if (result != kStatus_Success)
    {
        return result;
    }
    result = NETC_Phy8201SetUp(&s_phy_handle[NETC_SWT_PORT0]);
    if (result != kStatus_Success)
    {
        return result;
    }
#endif

#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT == NETC_SWT_PORT1)) || \
    (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT == NETC_SWT_PORT1))
    /* Initialize PHY for switch port1. */
    phy8211Config.resource = &s_phy_resource[NETC_SWT_PORT1];
    phy8211Config.phyAddr  = BOARD_SWT_PORT1_PHY_ADDR;
    result                 = NETC_PHY_SetPort(NETC_SWT_PORT1, &phy8211Config);
    if (result != kStatus_Success)
    {
        return result;
    }
#endif

#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT == NETC_SWT_PORT2)) || \
    (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT == NETC_SWT_PORT2))
    /* Initialize PHY for switch port2. */
    phy8211Config.resource = &s_phy_resource[NETC_SWT_PORT2];
    phy8211Config.phyAddr  = BOARD_SWT_PORT2_PHY_ADDR;
    result                 = APP_PHY_SetPort(NETC_SWT_PORT2, &phy8211Config);
    if (result != kStatus_Success)
    {
        return result;
    }
#endif

#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT == NETC_SWT_PORT3)) || \
    (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT == NETC_SWT_PORT3))
    /* Initialize PHY for switch port3. */
    phy8211Config.resource = &s_phy_resource[NETC_SWT_PORT3];
    phy8211Config.phyAddr  = BOARD_SWT_PORT3_PHY_ADDR;
    result                 = APP_PHY_SetPort(NETC_SWT_PORT3, &phy8211Config);
    if (result != kStatus_Success)
    {
        return result;
    }
#endif
    return result;
}
status_t NETC_PHY_GetLinkStatus(uint32_t port, bool *link)
{
    return PHY_GetLinkStatus(&s_phy_handle[port], link);
}

void NETC_PHY_GetLinkMode(uint32_t port,
                                netc_hw_mii_mode_t *mode)
{
    switch (port)
    {
        case NETC_EP0_PORT:
            *mode = kNETC_RmiiMode;
            break;
        case NETC_SWT_PORT0:
            *mode = kNETC_RmiiMode;
            break;
        case NETC_SWT_PORT1:
            *mode = kNETC_RgmiiMode;
            break;
        case NETC_SWT_PORT2:
            *mode = kNETC_RgmiiMode;
            break;
        case NETC_SWT_PORT3:
            *mode = kNETC_RgmiiMode;
            break;
        default:
            assert(false);
            break;
    }
}

#ifdef NETC_EP0_ENABLED
static status_t NETC_EP0_Init(int portIndex, uint8_t *macAddr)
{
    assert(portIndex < SOEM_PORT_NUM);
    status_t result                  = kStatus_Success;
    netc_rx_bdr_config_t rxBdrConfig = {0};
    netc_tx_bdr_config_t txBdrConfig = {0};
    netc_bdr_config_t bdrConfig      = {.rxBdrConfig = &rxBdrConfig, .txBdrConfig = &txBdrConfig};
    netc_hw_mii_mode_t phyMode;
    netc_hw_mii_speed_t phySpeed = kNETC_MiiSpeed100M;
    netc_hw_mii_duplex_t phyDuplex = kNETC_MiiFullDuplex;
    ep_config_t ep_config;

    /* BD ring configuration. */
    bdrConfig.rxBdrConfig[0].bdArray       = &g_rxBuffDescrip[portIndex][0];
    bdrConfig.rxBdrConfig[0].len           = NETC_RXBD_NUM;
    bdrConfig.rxBdrConfig[0].buffAddrArray = &rxBuffAddrArray[portIndex][0];
    bdrConfig.rxBdrConfig[0].buffSize      = EXAMPLE_EP_RXBUFF_SIZE_ALIGN;
    bdrConfig.rxBdrConfig[0].extendDescEn  = false;
    bdrConfig.rxBdrConfig[0].enThresIntr   = false;
    bdrConfig.rxBdrConfig[0].enCoalIntr    = false;

    bdrConfig.txBdrConfig[0].bdArray      = &g_txBuffDescrip[portIndex][0];
    bdrConfig.txBdrConfig[0].len          = NETC_TXBD_NUM;
    bdrConfig.txBdrConfig[0].dirtyArray   = &g_txDirty[portIndex][0];
    bdrConfig.txBdrConfig[0].enIntr       = false;

    NETC_PHY_GetLinkMode(NETC_EP0_PORT, &phyMode);

    /* Endpoint configuration. */
    (void)EP_GetDefaultConfig(&ep_config);
    ep_config.si                    = EXAMPLE_EP_SI;
    ep_config.siConfig.txRingUse    = 1;
    ep_config.siConfig.rxRingUse    = 1;
    ep_config.port.ethMac.miiMode   = phyMode;
    ep_config.port.ethMac.miiSpeed  = phySpeed;
    ep_config.port.ethMac.miiDuplex = phyDuplex;
#ifdef EXAMPLE_ENABLE_CACHE_MAINTAIN
    ep_config.rxCacheMaintain = true;
    ep_config.txCacheMaintain = true;
#endif
#if (defined(FSL_FEATURE_NETC_HAS_ERRATA_052167) && FSL_FEATURE_NETC_HAS_ERRATA_052167)
    /* ERR052167: Actual MAC Tx IPG is longer than configured when transmitting back-to-back packets in MII half duplex
    mode by approximately 15 extra bytes. For example, when configured for IPG=12, the actual IPG will be
    approximately 27. The net result is that maximum throughput will be reduced also in the absence of half-duplex
    collision/retry events. When using MII protocol, using full-duplex mode is recommended instead of half-duplex. If
    using MII half-duplex mode, additional bandwidth loss should be expected and accounted for due to extended IPG. */
    assert(!((phyMode == kNETC_MiiMode) && (phyDuplex == kNETC_MiiHalfDuplex)));
#endif
    result = EP_Init(&g_ep0_handle, macAddr, &ep_config, &bdrConfig);
    if (result != kStatus_Success)
    {
        return result;
    }
    return kStatus_Success;
}
#endif

#ifdef NETC_SWT_ENABLED
static status_t NETC_SWT_AddTableEntry(uint32_t swtPortBitMap)
{
    status_t result = kStatus_Success;
    uint32_t entryID;

#if defined(EXAMPLE_SWT_USE_IPF) && EXAMPLE_SWT_USE_IPF
    netc_tb_ipf_config_t ipfEntryCfg;

    memset(&ipfEntryCfg, 0U, sizeof(netc_tb_ipf_config_t));
    ipfEntryCfg.keye.srcPortMask = swtPortBitMap;
    ipfEntryCfg.cfge.hr          = kNETC_SoftwareDefHR0;
    ipfEntryCfg.cfge.fltfa       = kNETC_IPFRedirectToMgmtPort;

    /* Frame from used port redirect to management port. */
    for (uint32_t i = 0; i < NETC_SWT_MAX_PORT_NUM; i++)
    {
        /* Only check the enabled port. */
        if (((1U << i) & swtPortBitMap) == 0U)
        {
            continue;
        }

        ipfEntryCfg.keye.srcPort = i;
        result                   = SWT_RxIPFAddTableEntry(&g_swt_handle, &ipfEntryCfg, &entryID);
        if ((kStatus_Success != result) && (entryID != 0xFFFFFFFF))
        {
            PRINTF("\r\n%s: %d, Failed to add IPF table!, result = %u\r\n, entryID = %u", __func__, __LINE__, result,
                   entryID);
            return kStatus_Fail;
        }
    }
#else
    /* Set FDB table, input frame only forwards to pseudo MAC port. */
    netc_tb_fdb_config_t fdbEntryCfg = {
        .keye.fid = EXAMPLE_FRAME_FID, .cfge.portBitmap = (1U << NETC_SWT_PSEUDO_PORT), .cfge.dynamic = 1};
    memset(&fdbEntryCfg.keye.macAddr[0], 0xFF, 6U);
    result = SWT_BridgeAddFDBTableEntry(&g_swt_handle, &fdbEntryCfg, &entryID);
    if ((kStatus_Success != result) || (0xFFFFFFFFU == entryID))
    {
        PRINTF("\r\n%s: %d, Failed to add FDB table!, result = %d, entryID = %d\r\n", __func__, __LINE__, result,
               entryID);
        return kStatus_Fail;
    }
#endif

    return result;
}

static status_t NETC_SWT_Init(uint8_t *macAddr,
                              bool priUsesSwt, int priSwtPort,
                              bool redUsesSwt, int redSwtPort)
{

    status_t result                  = kStatus_Success;
    netc_rx_bdr_config_t rxBdrConfig = {0};
    netc_tx_bdr_config_t txBdrConfig = {0};
    netc_bdr_config_t bdrConfig      = {.rxBdrConfig = &rxBdrConfig, .txBdrConfig = &txBdrConfig};
    netc_hw_mii_mode_t phyMode;
    netc_hw_mii_speed_t phySpeed = kNETC_MiiSpeed100M;
    netc_hw_mii_duplex_t phyDuplex = kNETC_MiiFullDuplex;
    ep_config_t g_ep_config;
    uint32_t swtPortBitMap = 0;

    int i = 0;
    if (priUsesSwt) {
        swtPortBitMap |= 1U << (priSwtPort - NETC_SWT_PORT0);

        bdrConfig.rxBdrConfig[i].bdArray       = &g_rxBuffDescrip[0][0];
        bdrConfig.rxBdrConfig[i].len           = NETC_RXBD_NUM;
        bdrConfig.rxBdrConfig[i].extendDescEn  = false;
        bdrConfig.rxBdrConfig[i].buffAddrArray = &rxBuffAddrArray[0][0];
        bdrConfig.rxBdrConfig[i].buffSize      = EXAMPLE_EP_RXBUFF_SIZE_ALIGN;
        bdrConfig.rxBdrConfig[i].enThresIntr   = false;
        bdrConfig.rxBdrConfig[i].enCoalIntr    = false;

        bdrConfig.txBdrConfig[i].bdArray      = &g_txBuffDescrip[0][0];
        bdrConfig.txBdrConfig[i].len          = NETC_TXBD_NUM;
        bdrConfig.txBdrConfig[i].dirtyArray   = &g_txDirty[0][0];
        bdrConfig.txBdrConfig[i].enIntr       = false;
        i++;
    }

    if (redUsesSwt) {
        swtPortBitMap |= 1U << (redSwtPort - NETC_SWT_PORT0);

        bdrConfig.rxBdrConfig[i].bdArray       = &g_rxBuffDescrip[1][0];
        bdrConfig.rxBdrConfig[i].len           = NETC_RXBD_NUM;
        bdrConfig.rxBdrConfig[i].extendDescEn  = false;
        bdrConfig.rxBdrConfig[i].buffAddrArray = &rxBuffAddrArray[1][0];
        bdrConfig.rxBdrConfig[i].buffSize      = EXAMPLE_EP_RXBUFF_SIZE_ALIGN;
        bdrConfig.rxBdrConfig[i].enThresIntr   = false;
        bdrConfig.rxBdrConfig[i].enCoalIntr    = false;

        bdrConfig.txBdrConfig[i].bdArray      = &g_txBuffDescrip[1][0];
        bdrConfig.txBdrConfig[i].len          = NETC_TXBD_NUM;
        bdrConfig.txBdrConfig[i].dirtyArray   = &g_txDirty[1][0];
        bdrConfig.txBdrConfig[i].enIntr       = false;
    }

    (void)EP_GetDefaultConfig(&g_ep_config);
    g_ep_config.si                 = EXAMPLE_SWT_SI;
    g_ep_config.siConfig.txRingUse = 1;
    g_ep_config.siConfig.rxRingUse = 1;

#ifdef EXAMPLE_ENABLE_CACHE_MAINTAIN
    g_ep_config.rxCacheMaintain = true;
    g_ep_config.txCacheMaintain = true;
#endif
    result = EP_Init(&g_ep1_handle, macAddr, &g_ep_config, &bdrConfig);
    if (result != kStatus_Success)
    {
        return result;
    }

    SWT_GetDefaultConfig(&g_swt_config);

    for (i = 0; i < NETC_SWT_MAX_PORT_NUM; i++) {
        /* Only check the enabled port. */
        if (((1U << i) & swtPortBitMap) == 0U)
        {
            continue;
        }

        NETC_PHY_GetLinkMode(NETC_SWT_PORT0 + i, &phyMode);

        g_swt_config.ports[i].ethMac.miiMode   = phyMode;
        g_swt_config.ports[i].ethMac.miiSpeed  = phySpeed;
        g_swt_config.ports[i].ethMac.miiDuplex = phyDuplex;
    }

    g_swt_config.bridgeCfg.dVFCfg.portMembership = (1U << NETC_SWT_MAX_PORT_NUM) | swtPortBitMap;
#if defined(EXAMPLE_SWT_USE_IPF) && EXAMPLE_SWT_USE_IPF
    g_swt_config.ports[0].commonCfg.ipfCfg.enIPFTable = true;
    g_swt_config.ports[2].commonCfg.ipfCfg.enIPFTable = true;
#else
    g_swt_config.bridgeCfg.dVFCfg.enUseFilterID = true;
    g_swt_config.bridgeCfg.dVFCfg.filterID      = EXAMPLE_FRAME_FID;
    g_swt_config.bridgeCfg.dVFCfg.mfo           = kNETC_FDBLookUpWithDiscard;
    g_swt_config.bridgeCfg.dVFCfg.mlo           = kNETC_DisableMACLearn;
#endif

    g_swt_config.cmdRingUse            = 1U;
    g_swt_config.cmdBdrCfg[0].bdBase   = &g_cmdBuffDescrip[0];
    g_swt_config.cmdBdrCfg[0].bdLength = NETC_SWT_MGMT_BD_NUM;

    result = SWT_Init(&g_swt_handle, &g_swt_config);
    if (result != kStatus_Success)
    {
        PRINTF("\r\n%s: %d, Failed to initialize switch!\r\n", __func__, __LINE__);
        return result;
    }

    /* Configure switch transfer resource. */
    swtTxRxConfig.enUseMgmtRxBdRing            = false;
    swtTxRxConfig.enUseMgmtTxBdRing            = true;
    swtTxRxConfig.mgmtTxBdrConfig.bdArray      = &g_mgmtTxBuffDescrip[0];
    swtTxRxConfig.mgmtTxBdrConfig.len          = NETC_SWT_MGMT_BD_NUM;
    swtTxRxConfig.mgmtTxBdrConfig.dirtyArray   = &g_mgmtTxDirty[0];

#ifdef EXAMPLE_ENABLE_CACHE_MAINTAIN
    swtTxRxConfig.rxCacheMaintain = true;
    swtTxRxConfig.txCacheMaintain = true;
#endif
    result = SWT_ManagementTxRxConfig(&g_swt_handle, &g_ep1_handle, &swtTxRxConfig);
    if (kStatus_Success != result)
    {
        PRINTF("\r\n%s: %d, Failed to config TxRx!\r\n", __func__, __LINE__);
        return result;
    }

    result = NETC_SWT_AddTableEntry(swtPortBitMap);
    if (kStatus_Success != result)
    {
        return kStatus_Fail;
    }

    return kStatus_Success;
}
#endif

uint64_t get_system_time(void)
{
    uint64_t base1;
    uint64_t base2;
    uint32_t cur_nsec;

    do
    {
        base1 = system_time_nsec;
        cur_nsec = GPT_GetCurrentTimerCount(SYSTEM_TIMER);
        base2 = system_time_nsec;
    }
    while (base1 != base2);

    return base1 + (uint64_t)cur_nsec * system_time_granularity_nsec;
}

void system_time_wait_until_nsec(uint64_t nsec_target)
{
	while (nsec_target > get_system_time());
}

void osal_get_system_time(struct timeval *current_time)
{
	uint64_t nsec = get_system_time();
	current_time->tv_sec  = nsec / 1000000000UL;
	current_time->tv_usec = (nsec % 1000000000UL) / 1000;
	return;
}

__WEAK void wakeup_rt_task(void)
{
    __NOP();
}

void SYSTEM_TIMER_IRQHandler(void)
{
	/* Clear interrupt flag. */
	GPT_ClearStatusFlags(SYSTEM_TIMER, kGPT_OutputCompare1Flag);

	system_time_nsec += system_time_cycle_nsec;
    wakeup_rt_task();
	/* Add for ARM errata 838869, affects Cortex-M4, Cortex-M4F, Cortex-M7, Cortex-M7F Store immediate overlapping
	   exception return operation might vector to incorrect interrupt */
#if defined __CORTEX_M && (__CORTEX_M == 4U || __CORTEX_M == 7U)
	__DSB();
#endif
}

void system_time_init(uint32_t priority, uint32_t  cyclePeriod_nsec)
{
	uint32_t gptFreq;
	gpt_config_t gptConfig;

	assert(priority < (1UL << __NVIC_PRIO_BITS));
    gptFreq = SYSTEM_TIMER_CLK_FREQ;
    system_time_cycle_nsec = cyclePeriod_nsec;
    system_time_granularity_nsec = 1000000000UL / gptFreq;
	GPT_GetDefaultConfig(&gptConfig);
	GPT_Init(SYSTEM_TIMER, &gptConfig);

	/* Divide GPT clock source frequency to SYSTEM_TIMER_CLK_FREQ*/
	GPT_SetClockDivider(SYSTEM_TIMER, 1UL);
	GPT_SetOutputCompareValue(SYSTEM_TIMER, kGPT_OutputCompare_Channel1, \
                              (uint32_t)(((uint64_t)cyclePeriod_nsec * gptFreq) / 1000000000ULL));
	/* Enable GPT Output Compare1 interrupt */
	GPT_EnableInterrupts(SYSTEM_TIMER, kGPT_OutputCompare1InterruptEnable);
	/* Enable at the Interrupt */
	NVIC_SetPriority(SYSTEM_TIMER_IRQ_ID, priority);
	EnableIRQ(SYSTEM_TIMER_IRQ_ID);
	GPT_StartTimer(SYSTEM_TIMER);
}

/* OSHW: register enet port to SOEM stack */
status_t if_port_init(void)
{
    status_t status;

    struct soem_if_port soem_port = {0};
#ifdef NETC_SWT_ENABLED
    bool priUsesSwt = 0, redUsesSwt = 0;
    int priSwtPort = 0, redSwtPort = 0;
#endif

    uint8_t macAddr[6] = { 0x02, 0x03, 0x04, 0x05, 0x06, 0x07 };

#ifdef SOEM_PRIMARY_PORT
#if (SOEM_PRIMARY_PORT == NETC_EP0_PORT)
    status = NETC_EP0_Init(SOEM_PRI_PORT,  macAddr);
    if (status != kStatus_Success)
    {
        return status;
    }
    strncpy(soem_port.dev_name, "netc_ep", SOEM_DEV_NAME_MAXLEN);
	soem_port.port_init = netc_ep_init;
	soem_port.port_send = netc_ep_send;
	soem_port.port_recv = netc_ep_recv;
	soem_port.port_close = netc_ep_close;
	soem_port.port_link_status= netc_ep_link_status;
#else
    priUsesSwt = 1;
    priSwtPort = SOEM_PRIMARY_PORT;
    strncpy(soem_port.dev_name, "netc_swt", SOEM_DEV_NAME_MAXLEN);
    soem_port.port_init = netc_swt_init;
	soem_port.port_send = netc_swt_send;
	soem_port.port_recv = netc_swt_recv;
	soem_port.port_close = netc_swt_close;
	soem_port.port_link_status= netc_swt_link_status;
#endif
    if_pri_port.g_txFrame = g_txFrame[0];
    soem_port.port_pri = &if_pri_port;
    strncpy(soem_port.ifname, SOEM_PRIMARY_PORT_NAME, SOEM_IF_NAME_MAXLEN);

    register_soem_port(&soem_port);
#endif

#ifdef SOEM_SECONDARY_PORT
    macAddr[0] = 0x06;
#if (SOEM_SECONDARY_PORT == NETC_EP0_PORT)

    status = NETC_EP0_Init(SOEM_RED_PORT,  macAddr);
    if (status != kStatus_Success)
    {
        return status;
    }
    strncpy(soem_port.dev_name, "netc_ep", SOEM_DEV_NAME_MAXLEN);
 	soem_port.port_init = netc_ep_init;
	soem_port.port_send = netc_ep_send;
	soem_port.port_recv = netc_ep_recv;
	soem_port.port_close = netc_ep_close;
	soem_port.port_link_status= netc_ep_link_status;
#else
    redUsesSwt = 1;
    redSwtPort = SOEM_SECONDARY_PORT;
    strncpy(soem_port.dev_name, "netc_swt", SOEM_DEV_NAME_MAXLEN);
    soem_port.port_init = netc_swt_init;
	soem_port.port_send = netc_swt_send;
	soem_port.port_recv = netc_swt_recv;
	soem_port.port_close = netc_swt_close;
	soem_port.port_link_status= netc_swt_link_status;
#endif
    if_red_port.g_txFrame = g_txFrame[1];
    soem_port.port_pri = &if_red_port;
    strncpy(soem_port.ifname, SOEM_SECONDARY_PORT_NAME, SOEM_IF_NAME_MAXLEN);

    register_soem_port(&soem_port);
#endif

#ifdef NETC_SWT_ENABLED
    if (priUsesSwt == 0) {
        macAddr[0] = 0x06;
    }

    status = NETC_SWT_Init(macAddr, priUsesSwt, priSwtPort, redUsesSwt, redSwtPort);
    if (status != kStatus_Success)
    {
        return status;
    }
#endif

    return kStatus_Success;
};

status_t BOARD_InitHardware(void)
{
    status_t result = kStatus_Success;
    BOARD_ConfigMPU();
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitDebugConsole();
#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT == NETC_SWT_PORT2)) || \
     (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT == NETC_SWT_PORT2))
    BOARD_InitSwtPort2Pins();
#endif
#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT == NETC_SWT_PORT3)) || \
     (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT == NETC_SWT_PORT3))
    BOARD_InitSwtPort3Pins();
#endif
    BOARD_NETC_Init();

    for (uint8_t ring = 0U; ring < SOEM_PORT_NUM; ring++)
    {
        for (int index = 0U; index < NETC_RXBD_NUM; index++)
        {
            rxBuffAddrArray[ring][index] = (uint64_t)(uintptr_t)&g_rxDataBuff[ring][index];
        }
    }

    result = NETC_MDIO_Init();
    if (result != kStatus_Success)
    {
        PRINTF("\r\nMDIO Init failed!\r\n");
        return result;
    }

    result = NETC_PHY_Init();
    if (result != kStatus_Success)
    {
        PRINTF("\r\nPHY Init failed!\r\n");
        return result;
    }

    return result;
}
