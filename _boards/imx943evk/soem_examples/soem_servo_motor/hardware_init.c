/*
 * Copyright 2024-2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/*${header:start}*/
#include "pin_mux.h"
#include "clock_config.h"
#include "board.h"
#include "app.h"
#include "fsl_power.h"
/*${header:end}*/

/*${variable:start}*/

#define NETC_PORT_NUM (NETC_EP_MAX_NUM + NETC_SWT_MAX_PORT_NUM)

static netc_mdio_handle_t s_emdio_handle;

#if defined(NETC_SWT_PORT0_ENABLED) || defined(NETC_SWT_PORT1_ENABLED)
static phy_dp8384x_resource_t s_phy_dp8384x_resource;
#endif

#if defined(NETC_EP0_ENABLED) || defined(NETC_EP1_ENABLED) || defined(NETC_SWT_PORT2_ENABLED)
static phy_rtl8211f_resource_t s_phy_rtl8211f_resource;
#endif

static uint8_t s_phy_addr[NETC_PORT_NUM] = NETC_PHY_ADDR;
static phy_handle_t s_phy_handle[NETC_PORT_NUM];

/* ENTC EP0 is enabled */
#ifdef NETC_EP0_ENABLED
/* Buffer descriptor resource. */
AT_NONCACHEABLE_SECTION_ALIGN(static netc_rx_bd_t ep0_rxBuffDescrip[NETC_RXBD_NUM], NETC_EP_BD_ALIGN);
AT_NONCACHEABLE_SECTION_ALIGN(static uint8_t ep0_rxDataBuff[NETC_RXBD_NUM][NETC_EP_RXBUFF_SIZE_ALIGN],
                              NETC_EP_BUFF_SIZE_ALIGN);
AT_NONCACHEABLE_SECTION_ALIGN(static uint8_t ep0_txFrame[NETC_EP_TXBUFF_SIZE], NETC_EP_BUFF_SIZE_ALIGN);
static uint64_t ep0_rxBuffAddrArray[NETC_RXBD_NUM];

AT_NONCACHEABLE_SECTION_ALIGN(static netc_tx_bd_t ep0_txBuffDescrip[NETC_TXBD_NUM], NETC_EP_BD_ALIGN);
static netc_tx_frame_info_t ep0_txDirty[NETC_TXBD_NUM];
#endif

/* ENTC EP1 is enabled */
#ifdef NETC_EP1_ENABLED
/* Buffer descriptor resource. */
AT_NONCACHEABLE_SECTION_ALIGN(static netc_rx_bd_t ep1_rxBuffDescrip[NETC_RXBD_NUM], NETC_EP_BD_ALIGN);
AT_NONCACHEABLE_SECTION_ALIGN(static uint8_t ep1_rxDataBuff[NETC_RXBD_NUM][NETC_EP_RXBUFF_SIZE_ALIGN],
                              NETC_EP_BUFF_SIZE_ALIGN);
AT_NONCACHEABLE_SECTION_ALIGN(static uint8_t ep1_txFrame[NETC_EP_TXBUFF_SIZE], NETC_EP_BUFF_SIZE_ALIGN);
static uint64_t ep1_rxBuffAddrArray[NETC_RXBD_NUM];

AT_NONCACHEABLE_SECTION_ALIGN(static netc_tx_bd_t ep1_txBuffDescrip[NETC_TXBD_NUM], NETC_EP_BD_ALIGN);
static netc_tx_frame_info_t ep1_txDirty[NETC_TXBD_NUM];
#endif

/* ENTC Switch is enabled */
#ifdef NETC_SWT_ENABLED

/* Buffer descriptor resource. */
AT_NONCACHEABLE_SECTION_ALIGN(static netc_rx_bd_t swt_rxBuffDescrip[NETC_RXBD_NUM], NETC_EP_BD_ALIGN);
AT_NONCACHEABLE_SECTION_ALIGN(static uint8_t swt_rxDataBuff[NETC_RXBD_NUM][NETC_EP_RXBUFF_SIZE_ALIGN],
                              NETC_EP_BUFF_SIZE_ALIGN);
#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT > NETC_EP1_PORT))
AT_NONCACHEABLE_SECTION_ALIGN(static uint8_t swt_txFrame_pri[NETC_EP_TXBUFF_SIZE], NETC_EP_BUFF_SIZE_ALIGN);
#endif

#if (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT > NETC_EP1_PORT))
AT_NONCACHEABLE_SECTION_ALIGN(static uint8_t swt_txFrame_sec[NETC_EP_TXBUFF_SIZE], NETC_EP_BUFF_SIZE_ALIGN);
#endif

static uint64_t swt_rxBuffAddrArray[NETC_RXBD_NUM];
AT_NONCACHEABLE_SECTION_ALIGN(static netc_tx_bd_t swt_mgmtTxBuffDescrip[NETC_TXBD_NUM], NETC_EP_BD_ALIGN);
static netc_tx_frame_info_t swt_mgmtTxDirty[NETC_TXBD_NUM];
AT_NONCACHEABLE_SECTION_ALIGN(static netc_cmd_bd_t swt_cmdBuffDescrip[NETC_SWT_CMD_BD_NUM], NETC_EP_BD_ALIGN);
struct netc_swt_if_handle_t swt_if_handle = {
    .si                = NETC_SWT_SI,
    .cmdBdNum          = NETC_SWT_CMD_BD_NUM,
    .cmdBuffDescrip    = &swt_cmdBuffDescrip[0],
    .mgmtTxBdNum       = NETC_TXBD_NUM,
    .mgmtTxDirty       = &swt_mgmtTxDirty[0],
    .mgmtTxBuffDescrip = &swt_mgmtTxBuffDescrip[0],
    .rxBdNum           = NETC_RXBD_NUM,
    .rxBuffSize        = NETC_EP_BD_ALIGN,
    .rxBuffDescrip     = &swt_rxBuffDescrip[0],
    .rxFrame           = &swt_rxDataBuff[0][0],
    .rxBuffAddrArray   = &swt_rxBuffAddrArray[0],
};
#endif

#ifdef SOEM_PRIMARY_PORT
#if (SOEM_PRIMARY_PORT == NETC_EP0_PORT)
struct netc_ep_if_port if_pri_port = {
    .rxBdNum         = NETC_RXBD_NUM,
    .rxBuffAddrArray = &ep0_rxBuffAddrArray[0],
    .rxBuffSize      = NETC_EP_RXBUFF_SIZE_ALIGN,
    .rxBuffDescrip   = &ep0_rxBuffDescrip[0],
    .rxFrame         = &ep0_rxDataBuff[0][0],
    .txBdNum         = NETC_TXBD_NUM,
    .txBuffDescrip   = &ep0_txBuffDescrip[0],
    .txFrame         = &ep0_txFrame[0],
    .txDirty         = &ep0_txDirty[0],
    .phy_handle      = &s_phy_handle[SOEM_PRIMARY_PORT],
    .si              = NETC_EP0_SI,
};
#elif (SOEM_PRIMARY_PORT == NETC_EP1_PORT)
struct netc_ep_if_port if_pri_port = {
    .rxBdNum         = NETC_RXBD_NUM,
    .rxBuffAddrArray = &ep1_rxBuffAddrArray[0],
    .rxBuffSize      = NETC_EP_RXBUFF_SIZE_ALIGN,
    .rxBuffDescrip   = &ep1_rxBuffDescrip[0],
    .rxFrame         = &ep1_rxDataBuff[0][0],
    .txBdNum         = NETC_TXBD_NUM,
    .txBuffDescrip   = &ep1_txBuffDescrip[0],
    .txFrame         = &ep1_txFrame[0],
    .txDirty         = &ep1_txDirty[0],
    .phy_handle      = &s_phy_handle[SOEM_PRIMARY_PORT],
    .si              = NETC_EP1_SI,
};
#else
struct netc_swt_if_port if_pri_port = {
    .hw_port    = (netc_hw_port_idx_t)(SOEM_PRIMARY_PORT - NETC_SWT_PORT0),
    .txFrame    = &swt_txFrame_pri[0],
    .phy_handle = &s_phy_handle[SOEM_PRIMARY_PORT],
};
#endif
#endif

#ifdef SOEM_SECONDARY_PORT
#if (SOEM_SECONDARY_PORT == NETC_EP0_PORT)
struct netc_ep_if_port if_red_port = {
    .rxBdNum         = NETC_RXBD_NUM,
    .rxBuffAddrArray = &ep0_rxBuffAddrArray[0],
    .rxBuffSize      = NETC_EP_RXBUFF_SIZE_ALIGN,
    .rxBuffDescrip   = &ep0_rxBuffDescrip[0],
    .rxFrame         = &ep0_rxDataBuff[0][0],
    .txBdNum         = NETC_TXBD_NUM,
    .txBuffDescrip   = &ep0_txBuffDescrip[0],
    .txFrame         = &ep0_txFrame[0],
    .txDirty         = &ep0_txDirty[0],
    .phy_handle      = &s_phy_handle[SOEM_SECONDARY_PORT],
    .si              = NETC_EP0_SI,
};
#elif (SOEM_SECONDARY_PORT == NETC_EP1_PORT)
struct netc_ep_if_port if_red_port = {
    .rxBdNum         = NETC_RXBD_NUM,
    .rxBuffAddrArray = &ep1_rxBuffAddrArray[0],
    .rxBuffSize      = NETC_EP_RXBUFF_SIZE_ALIGN,
    .rxBuffDescrip   = &ep1_rxBuffDescrip[0],
    .rxFrame         = &ep1_rxDataBuff[0][0],
    .txBdNum         = NETC_TXBD_NUM,
    .txBuffDescrip   = &ep1_txBuffDescrip[0],
    .txFrame         = &ep1_txFrame[0],
    .txDirty         = &ep1_txDirty[0],
    .phy_handle      = &s_phy_handle[SOEM_SECONDARY_PORT],
    .si              = NETC_EP1_SI,
};
#else
struct netc_swt_if_port if_red_port = {
    .hw_port    = (netc_hw_port_idx_t)(SOEM_SECONDARY_PORT - NETC_SWT_PORT0),
    .txFrame    = &swt_txFrame_sec[0],
    .phy_handle = &s_phy_handle[SOEM_SECONDARY_PORT],
};
#endif
#endif
volatile uint64_t system_time_nsec  = 0;
double system_time_granularity_nsec = 0.0;
uint32_t system_time_systick_last   = 0;

/*${variable:end}*/

/*${function:start}*/

netc_hw_mii_mode_t NETC_PHY_GetLinkMode(uint32_t port)
{
    switch (port)
    {
        case NETC_EP0_PORT:
        case NETC_EP1_PORT:
        case NETC_SWT_PORT2:
            return kNETC_RgmiiMode;
        case NETC_SWT_PORT0:
        case NETC_SWT_PORT1:
            return kNETC_MiiMode;
        default:
            assert(false);
            break;
    }
    return kNETC_RgmiiMode;
}

/* OSHW: register enet port to SOEM stack */
status_t if_port_init(void)
{
    status_t status;

    struct soem_if_port soem_port = {0};

#ifdef SOEM_PRIMARY_PORT
#if (SOEM_PRIMARY_PORT == NETC_EP0_PORT || SOEM_PRIMARY_PORT == NETC_EP1_PORT)
    strncpy(soem_port.dev_name, "netc_ep", SOEM_DEV_NAME_MAXLEN);
    soem_port.port_init        = netc_ep_init;
    soem_port.port_send        = netc_ep_send;
    soem_port.port_recv        = netc_ep_recv;
    soem_port.port_close       = netc_ep_close;
    soem_port.port_link_status = netc_ep_link_status;
#else
    strncpy(soem_port.dev_name, "netc_swt", SOEM_DEV_NAME_MAXLEN);
    soem_port.port_init        = netc_swt_port_init;
    soem_port.port_send        = netc_swt_port_send;
    soem_port.port_recv        = netc_swt_port_recv;
    soem_port.port_close       = netc_swt_port_close;
    soem_port.port_link_status = netc_swt_port_link_status;
#endif
    soem_port.port_pri   = &if_pri_port;
    if_pri_port.mii_mode = NETC_PHY_GetLinkMode(SOEM_PRIMARY_PORT);
    strncpy(soem_port.ifname, SOEM_PRIMARY_PORT_NAME, SOEM_IF_NAME_MAXLEN);
    register_soem_port(&soem_port);
#endif

#ifdef SOEM_SECONDARY_PORT
#if (SOEM_SECONDARY_PORT == NETC_EP0_PORT || SOEM_SECONDARY_PORT == NETC_EP1_PORT)
    strncpy(soem_port.dev_name, "netc_ep", SOEM_DEV_NAME_MAXLEN);
    soem_port.port_init        = netc_ep_init;
    soem_port.port_send        = netc_ep_send;
    soem_port.port_recv        = netc_ep_recv;
    soem_port.port_close       = netc_ep_close;
    soem_port.port_link_status = netc_ep_link_status;
#else
    strncpy(soem_port.dev_name, "netc_swt", SOEM_DEV_NAME_MAXLEN);
    soem_port.port_init        = netc_swt_port_init;
    soem_port.port_send        = netc_swt_port_send;
    soem_port.port_recv        = netc_swt_port_recv;
    soem_port.port_close       = netc_swt_port_close;
    soem_port.port_link_status = netc_swt_port_link_status;
#endif
    if_red_port.mii_mode = NETC_PHY_GetLinkMode(SOEM_SECONDARY_PORT);
    soem_port.port_pri   = &if_red_port;
    strncpy(soem_port.ifname, SOEM_SECONDARY_PORT_NAME, SOEM_IF_NAME_MAXLEN);

    register_soem_port(&soem_port);
#endif

#ifdef NETC_SWT_ENABLED
    struct netc_swt_if_port *if_port0 = NULL;
    struct netc_swt_if_port *if_port1 = NULL;
#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT != NETC_EP0_PORT && SOEM_PRIMARY_PORT != NETC_EP1_PORT))
    if_port0 = &if_pri_port;
#endif
#if (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT != NETC_EP0_PORT && SOEM_SECONDARY_PORT != NETC_EP1_PORT))
    if_port1 = &if_red_port;
#endif
    status = soem_netc_swt_init(&swt_if_handle, if_port0, if_port1);
    if (status != kStatus_Success)
    {
        return status;
    }
#endif

    return kStatus_Success;
};

status_t NETC_MDIO_Init(void)
{
    status_t result = kStatus_Success;

    netc_mdio_config_t mdioConfig = {
        .isPreambleDisable = false,
        .isNegativeDriven  = false,
        .srcClockHz        = CLOCK_GetRate(kCLOCK_Enet),
    };

    mdioConfig.mdio.type = kNETC_EMdio;
    result               = NETC_MDIOInit(&s_emdio_handle, &mdioConfig);
    if (result != kStatus_Success)
    {
        return result;
    }
    return result;
}
/* Board issue is causing mdio access error. Workaround is adding delay between mdio accesses. */
static status_t NETC_EMDIOWrite(uint8_t phyAddr, uint8_t regAddr, uint16_t data)
{
    SDK_DelayAtLeastUs(1000, SDK_DEVICE_MAXIMUM_CPU_CLOCK_FREQUENCY);
    return NETC_MDIOWrite(&s_emdio_handle, phyAddr, regAddr, data);
}

static status_t NETC_EMDIORead(uint8_t phyAddr, uint8_t regAddr, uint16_t *pData)
{
    SDK_DelayAtLeastUs(1000, SDK_DEVICE_MAXIMUM_CPU_CLOCK_FREQUENCY);
    return NETC_MDIORead(&s_emdio_handle, phyAddr, regAddr, pData);
}

status_t NETC_PHY_Init(void)
{
    status_t result = kStatus_Success;
    phy_config_t *phyConfig;
#if defined(NETC_EP0_ENABLED) || defined(NETC_EP1_ENABLED) || defined(NETC_SWT_PORT2_ENABLED)
    /* phyrtl8211f */
    phy_config_t phy8211Config = {
        .autoNeg   = true,
        .speed     = kPHY_Speed1000M,
        .duplex    = kPHY_FullDuplex,
        .enableEEE = false,
        .ops       = &phyrtl8211f_ops,
    };

    s_phy_rtl8211f_resource.write = NETC_EMDIOWrite;
    s_phy_rtl8211f_resource.read  = NETC_EMDIORead;
    phy8211Config.resource        = &s_phy_rtl8211f_resource;
#endif

#if defined(NETC_SWT_PORT0_ENABLED) || defined(NETC_SWT_PORT1_ENABLED)
    /* phydp8384x */
    phy_config_t phy8384xConfig = {
        .autoNeg   = true,
        .speed     = kPHY_Speed100M,
        .duplex    = kPHY_FullDuplex,
        .enableEEE = false,
        .ops       = &phydp8384x_ops,
    };

    s_phy_dp8384x_resource.write = NETC_EMDIOWrite;
    s_phy_dp8384x_resource.read  = NETC_EMDIORead;
    phy8384xConfig.resource      = &s_phy_dp8384x_resource.write;
#endif

    switch (SOEM_PRIMARY_PORT)
    {
#if defined(NETC_EP0_ENABLED) || defined(NETC_EP1_ENABLED) || defined(NETC_SWT_PORT2_ENABLED)
        case NETC_EP0_PORT:
        case NETC_EP1_PORT:
        case NETC_SWT_PORT2:
            phyConfig = &phy8211Config;
            break;
#endif
#if defined(NETC_SWT_PORT0_ENABLED) || defined(NETC_SWT_PORT1_ENABLED)
        case NETC_SWT_PORT0:
            phyConfig = &phy8384xConfig;
            break;
        case NETC_SWT_PORT1:
            phyConfig = &phy8384xConfig;
            break;
#endif
        default:
            assert(false);
            break;
    }

    phyConfig->phyAddr = s_phy_addr[SOEM_PRIMARY_PORT];
    result             = PHY_Init(&s_phy_handle[SOEM_PRIMARY_PORT], phyConfig);
    if (result != kStatus_Success)
    {
        return result;
    }
#ifdef SOEM_SECONDARY_PORT
    switch (SOEM_SECONDARY_PORT)
    {
#if defined(NETC_EP0_ENABLED) || defined(NETC_EP1_ENABLED) || defined(NETC_SWT_PORT2_ENABLED)
        case NETC_EP0_PORT:
        case NETC_EP1_PORT:
        case NETC_SWT_PORT2:
            phyConfig = &phy8211Config;
            break;
#endif
#if defined(NETC_SWT_PORT0_ENABLED) || defined(NETC_SWT_PORT1_ENABLED)
        case NETC_SWT_PORT0:
            phyConfig = &phy8384xConfig;
            break;
        case NETC_SWT_PORT1:
            phyConfig = &phy8384xConfig;
            break;
#endif
        default:
            assert(false);
            break;
    }

    phyConfig->phyAddr = s_phy_addr[SOEM_SECONDARY_PORT];
    result             = PHY_Init(&s_phy_handle[SOEM_SECONDARY_PORT], phyConfig);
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

void SysTick_Init(void)
{
    SysTick->LOAD                = 0x00FFFFFF;
    SysTick->VAL                 = 0U;
    system_time_systick_last     = SysTick->LOAD;
    SysTick->CTRL                = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
    system_time_granularity_nsec = 1000000000UL / (double)SystemCoreClock;
}

uint64_t get_system_time(void)
{
    uint64_t time_base;
    uint64_t delta_ns;
    uint32_t last_base;
    uint32_t value;
    uint32_t delta;

    for (;;)
    {
        time_base = system_time_nsec;
        last_base = system_time_systick_last;
        value     = SysTick->VAL;

        if (last_base < value)
        {
            delta = last_base + (SysTick->LOAD - value);
        }
        else
        {
            delta = last_base - value;
        }

        delta_ns = (uint64_t)(delta * system_time_granularity_nsec);
        DisableIRQ(SYSTEM_TIMER_IRQ_ID);
        if ((time_base == system_time_nsec) && (last_base == system_time_systick_last))
        {
            system_time_systick_last = value;
            system_time_nsec += delta_ns;
            delta_ns = system_time_nsec;
            EnableIRQ(SYSTEM_TIMER_IRQ_ID);
            return delta_ns;
        }
        EnableIRQ(SYSTEM_TIMER_IRQ_ID);
    }
}

void system_time_wait_until_nsec(uint64_t nsec_target)
{
    while (nsec_target > get_system_time())
        ;
}

void osal_get_system_time(struct timeval *current_time)
{
    uint64_t nsec         = get_system_time();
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

    wakeup_rt_task();
    /* Add for ARM errata 838869, affects Cortex-M4, Cortex-M4F, Cortex-M7, Cortex-M7F Store immediate overlapping
       exception return operation might vector to incorrect interrupt */
#if defined __CORTEX_M && (__CORTEX_M == 4U || __CORTEX_M == 7U)
    __DSB();
#endif
}

void system_time_init(uint32_t priority, uint32_t cyclePeriod_nsec)
{
    uint32_t gptFreq;
    gpt_config_t gptConfig;

    assert(priority < (1UL << __NVIC_PRIO_BITS));
    gptFreq = SYSTEM_TIMER_CLK_FREQ;
    GPT_GetDefaultConfig(&gptConfig);
    GPT_Init(SYSTEM_TIMER, &gptConfig);

    /* Divide GPT clock source frequency to SYSTEM_TIMER_CLK_FREQ*/
    GPT_SetClockDivider(SYSTEM_TIMER, 1UL);
    GPT_SetOutputCompareValue(SYSTEM_TIMER, kGPT_OutputCompare_Channel1,
                              (uint32_t)(((uint64_t)cyclePeriod_nsec * gptFreq) / 1000000000ULL));
    /* Enable GPT Output Compare1 interrupt */
    GPT_EnableInterrupts(SYSTEM_TIMER, kGPT_OutputCompare1InterruptEnable);
    /* Enable at the Interrupt */
    NVIC_SetPriority(SYSTEM_TIMER_IRQ_ID, priority);
    EnableIRQ(SYSTEM_TIMER_IRQ_ID);
    GPT_StartTimer(SYSTEM_TIMER);
}

status_t BOARD_InitHardware(void)
{
    status_t result = kStatus_Success;

    /* clang-format off */
    /* busNetcMixClk 133MHz */
    clk_t busmixClk = {
        .clkId = kCLOCK_Busnetcmix,
        .pclkId = kCLOCK_Syspll1dfs1div2, /* 400 MHz */
        .clkRoundOpt = SCMI_CLOCK_ROUND_AUTO,
        .rate = 133333333UL,
    };
    /* enetClk 666 MHz */
    clk_t enetClk = {
        .clkId = kCLOCK_Enet,
        .pclkId = kCLOCK_Syspll1dfs2, /* 666 MHz */
        .clkRoundOpt = SCMI_CLOCK_ROUND_AUTO,
        .rate = 666000000UL,
    };
    /* enetRefClk 250MHz */
    clk_t enetrefClk = {
        .clkId = kCLOCK_Enetref,
        .pclkId = kCLOCK_Syspll1dfs0, /* 1 GHz */
        .clkRoundOpt = SCMI_CLOCK_ROUND_AUTO,
        .rate = 250000000UL,
    };
    /* enetTimer1Clk 100MHz */
    clk_t enettimer1Clk = {
        .clkId = kCLOCK_Enettimer1,
        .pclkId = kCLOCK_Syspll1dfs0div2, /* 500 MHz */
        .clkRoundOpt = SCMI_CLOCK_ROUND_AUTO,
        .rate = 100000000UL,
    };

    /* mac0Clk(netc_switch_port0) 250MHz */
    clk_t mac0Clk = {
        .clkId = kCLOCK_Mac0,
        .pclkId = kCLOCK_Syspll1dfs0, /* syspll1 dfs0 = 1 GHz */
        .clkRoundOpt = SCMI_CLOCK_ROUND_AUTO,
        .rate = 250000000UL,
    };

    /* mac1Clk(netc_switch_port1) 250MHz */
    clk_t mac1Clk = {
        .clkId = kCLOCK_Mac1,
        .pclkId = kCLOCK_Syspll1dfs0, /* syspll1 dfs0 = 1 GHz */
        .clkRoundOpt = SCMI_CLOCK_ROUND_AUTO,
        .rate = 250000000UL,
    };

    /* mac2Clk(netc_switch_port2) 250MHz */
    clk_t mac2Clk = {
        .clkId = kCLOCK_Mac2,
        .pclkId = kCLOCK_Syspll1dfs0, /* syspll1 dfs0 = 1 GHz */
        .clkRoundOpt = SCMI_CLOCK_ROUND_AUTO,
        .rate = 250000000UL,
    };

    /* mac3Clk(enetc0) 250MHz */
    clk_t mac3Clk = {
        .clkId = kCLOCK_Mac3,
        .pclkId = kCLOCK_Syspll1dfs0, /* syspll1 dfs0 = 1 GHz */
        .clkRoundOpt = SCMI_CLOCK_ROUND_AUTO,
        .rate = 250000000UL,
    };

    /* mac4Clk(enetc1) 250MHz */
    clk_t mac4Clk = {
        .clkId = kCLOCK_Mac4,
        .pclkId = kCLOCK_Syspll1dfs0, /* syspll1 dfs0 = 1 GHz */
        .clkRoundOpt = SCMI_CLOCK_ROUND_AUTO,
        .rate = 250000000UL,
    };

    /* mac5Clk(enetc2) 250MHz */
    clk_t mac5Clk = {
        .clkId = kCLOCK_Mac5,
        .pclkId = kCLOCK_Syspll1dfs0, /* syspll1 dfs0 = 1 GHz */
        .clkRoundOpt = SCMI_CLOCK_ROUND_AUTO,
        .rate = 250000000UL,
    };

    pwr_s_t pwrst = {
        .did =  POWER_MIX_SLICE_IDX_NETC,
        .st = SCMI_POWER_DOMAIN_STATE_ON,
    };
    /* clang-format on */

    SystemPlatformInit();

    BOARD_InitDebugConsolePins();
    BOARD_InitNETC_ETH0_Pins();
    BOARD_InitNETC_ETH1_Pins();
    BOARD_InitNETC_ETH2_Pins();
    BOARD_InitNETC_ETH3_Pins();
    BOARD_InitNETC_ETH4_Pins();
    BOARD_InitI2C6Pins();

    BOARD_InitI2C3Pins();

    BOARD_InitGPIOPins();
    BOARD_BootClockRUN();
    BOARD_InitDebugConsole();
    BOARD_ConfigMPU();

    POWER_SetState(&pwrst);

    assert(POWER_GetState(&pwrst) == SCMI_POWER_DOMAIN_STATE_ON);

    rgpio_pin_config_t led_config = {
        kRGPIO_DigitalOutput,
        0,
    };
    RGPIO_PinInit(BOARD_LED_RGPIO, BOARD_LED_RGPIO_PIN, &led_config);

    CLOCK_SetParent(&busmixClk);
    CLOCK_SetRate(&busmixClk);
    CLOCK_EnableClock(busmixClk.clkId);

    CLOCK_SetParent(&enetClk);
    CLOCK_SetRate(&enetClk);
    CLOCK_EnableClock(enetClk.clkId);

    CLOCK_SetParent(&enetrefClk);
    CLOCK_SetRate(&enetrefClk);
    CLOCK_EnableClock(enetrefClk.clkId);

    CLOCK_SetParent(&enettimer1Clk);
    CLOCK_SetRate(&enettimer1Clk);
    CLOCK_EnableClock(enettimer1Clk.clkId);

    CLOCK_SetParent(&mac0Clk);
    CLOCK_SetRate(&mac0Clk);
    CLOCK_EnableClock(mac0Clk.clkId);

    CLOCK_SetParent(&mac1Clk);
    CLOCK_SetRate(&mac1Clk);
    CLOCK_EnableClock(mac1Clk.clkId);

    CLOCK_SetParent(&mac2Clk);
    CLOCK_SetRate(&mac2Clk);
    CLOCK_EnableClock(mac2Clk.clkId);

    CLOCK_SetParent(&mac3Clk);
    CLOCK_SetRate(&mac3Clk);
    CLOCK_EnableClock(mac3Clk.clkId);

    CLOCK_SetParent(&mac4Clk);
    CLOCK_SetRate(&mac4Clk);
    CLOCK_EnableClock(mac4Clk.clkId);

    CLOCK_SetParent(&mac5Clk);
    CLOCK_SetRate(&mac5Clk);
    CLOCK_EnableClock(mac5Clk.clkId);

    /* Select ETH signals to use */
    BOARD_EXPANDER_SetPinAsOutput(BOARD_PCA6416_I2C6_S3_ID, ETH2_SEL);
    BOARD_EXPANDER_SetPinAsOutput(BOARD_PCA6416_I2C6_S3_ID, ETH3_SEL);
    BOARD_EXPANDER_SetPinAsOutput(BOARD_PCA6416_I2C6_S3_ID, ETH4_SEL);

    BOARD_EXPANDER_SetPinToHigh(BOARD_PCA6416_I2C6_S3_ID, ETH2_SEL);
    BOARD_EXPANDER_SetPinToHigh(BOARD_PCA6416_I2C6_S3_ID, ETH3_SEL);
    BOARD_EXPANDER_SetPinToHigh(BOARD_PCA6416_I2C6_S3_ID, ETH4_SEL);

    /* PHY reset */
    BOARD_EXPANDER_SetPinAsOutput(BOARD_PCA6416_I2C3_S5_21_ID, ETH2_RST_B);
    BOARD_EXPANDER_SetPinAsOutput(BOARD_PCA6416_I2C3_S5_21_ID, ETH3_RST_B);
    BOARD_EXPANDER_SetPinAsOutput(BOARD_PCA6416_I2C3_S5_21_ID, ETH4_RST_B);

    BOARD_EXPANDER_SetPinToLow(BOARD_PCA6416_I2C3_S5_21_ID, ETH2_RST_B);
    SDK_DelayAtLeastUs(20000, SDK_DEVICE_MAXIMUM_CPU_CLOCK_FREQUENCY);
    BOARD_EXPANDER_SetPinToHigh(BOARD_PCA6416_I2C3_S5_21_ID, ETH2_RST_B);
    SDK_DelayAtLeastUs(100000, SDK_DEVICE_MAXIMUM_CPU_CLOCK_FREQUENCY);

    BOARD_EXPANDER_SetPinToLow(BOARD_PCA6416_I2C3_S5_21_ID, ETH3_RST_B);
    SDK_DelayAtLeastUs(20000, SDK_DEVICE_MAXIMUM_CPU_CLOCK_FREQUENCY);
    BOARD_EXPANDER_SetPinToHigh(BOARD_PCA6416_I2C3_S5_21_ID, ETH3_RST_B);
    SDK_DelayAtLeastUs(100000, SDK_DEVICE_MAXIMUM_CPU_CLOCK_FREQUENCY);

    BOARD_EXPANDER_SetPinToLow(BOARD_PCA6416_I2C3_S5_21_ID, ETH4_RST_B);
    SDK_DelayAtLeastUs(20000, SDK_DEVICE_MAXIMUM_CPU_CLOCK_FREQUENCY);
    BOARD_EXPANDER_SetPinToHigh(BOARD_PCA6416_I2C3_S5_21_ID, ETH4_RST_B);
    SDK_DelayAtLeastUs(100000, SDK_DEVICE_MAXIMUM_CPU_CLOCK_FREQUENCY);

    /*
     * PCS(Physical Coding Sublayer) protocols on link0-5,
     * xxxx xxxx xxxx xxx1: 1G SGMII
     * xxxx xxxx xxxx xx1x: OC-SGMII(i.e.: OverClock 2.5 G SGMII)
     */
    BLK_CTRL_NETCMIX->CFG_LINK_PCS_PROT_0 |=
        BLK_CTRL_NETCMIX_CFG_LINK_PCS_PROT_0_CFG_LINK_PCS_PROT_0(2U); /* OverClock 2.5 G SGMII */
    BLK_CTRL_NETCMIX->CFG_LINK_PCS_PROT_1 |=
        BLK_CTRL_NETCMIX_CFG_LINK_PCS_PROT_1_CFG_LINK_PCS_PROT_1(2U); /* OverClock 2.5 G SGMII */
    BLK_CTRL_NETCMIX->CFG_LINK_PCS_PROT_2 |=
        BLK_CTRL_NETCMIX_CFG_LINK_PCS_PROT_2_CFG_LINK_PCS_PROT_2(1U); /* 1G SGMII */
    BLK_CTRL_NETCMIX->CFG_LINK_PCS_PROT_3 |=
        BLK_CTRL_NETCMIX_CFG_LINK_PCS_PROT_3_CFG_LINK_PCS_PROT_3(1U); /* 1G SGMII */
    BLK_CTRL_NETCMIX->CFG_LINK_PCS_PROT_4 |=
        BLK_CTRL_NETCMIX_CFG_LINK_PCS_PROT_4_CFG_LINK_PCS_PROT_4(1U); /* 1G SGMII */
    BLK_CTRL_NETCMIX->CFG_LINK_PCS_PROT_5 |=
        BLK_CTRL_NETCMIX_CFG_LINK_PCS_PROT_5_CFG_LINK_PCS_PROT_5(1U); /* 1G SGMII */

    /*
     * MII protocol for port0~5
     * 0b0000..MII
     * 0b0001..RMII
     * 0b0010..RGMII
     * 0b0011..SGMII
     * 0b0100~0b1111..Reserved
     */
    BLK_CTRL_NETCMIX->NETC_LINK_CFG0 |= BLK_CTRL_NETCMIX_NETC_LINK_CFG0_MII_PROT(0x3U); /* SGMII */
    BLK_CTRL_NETCMIX->NETC_LINK_CFG1 |= BLK_CTRL_NETCMIX_NETC_LINK_CFG1_MII_PROT(0x3U); /* SGMII */
    BLK_CTRL_NETCMIX->NETC_LINK_CFG2 |= BLK_CTRL_NETCMIX_NETC_LINK_CFG2_MII_PROT(0x2U); /* RGMII */
    BLK_CTRL_NETCMIX->NETC_LINK_CFG3 |= BLK_CTRL_NETCMIX_NETC_LINK_CFG3_MII_PROT(0x2U); /* RGMII */
    BLK_CTRL_NETCMIX->NETC_LINK_CFG4 |= BLK_CTRL_NETCMIX_NETC_LINK_CFG4_MII_PROT(0x2U); /* RGMII */
    BLK_CTRL_NETCMIX->NETC_LINK_CFG5 |= BLK_CTRL_NETCMIX_NETC_LINK_CFG5_MII_PROT(0x2U); /* RGMII */

    /*
     * ETH2 selection: MAC2(switch port2) or MAC3(enetc1)
     * 0b - MAC2 selected
     * 1b - MAC3 selected
     */
    BLK_CTRL_NETCMIX->EXT_PIN_CONTROL &= ~BLK_CTRL_NETCMIX_EXT_PIN_CONTROL_mac2_mac3_sel(1U);

    /* Unlock the IERB. It will warm reset whole NETC. */
    NETC_PRIV->NETCRR &= ~NETC_PRIV_NETCRR_LOCK_MASK;
    while ((NETC_PRIV->NETCRR & NETC_PRIV_NETCRR_LOCK_MASK) != 0U)
    {
    }

    /* Lock the IERB. */
    NETC_PRIV->NETCRR |= NETC_PRIV_NETCRR_LOCK_MASK;
    while ((NETC_PRIV->NETCSR & NETC_PRIV_NETCSR_STATE_MASK) != 0U)
    {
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
        PRINTF("\r\n PHY Init failed!\r\n");
        return result;
    }

    return result;
}

/*${function:end}*/