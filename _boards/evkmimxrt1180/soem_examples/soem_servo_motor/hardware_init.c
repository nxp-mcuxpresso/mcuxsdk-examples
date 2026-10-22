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
#define NETC_EP0_PORT_PHY_RESET_PIN  RGPIO4, 13
#define NETC_SWT_PORT0_PHY_RESET_PIN RGPIO4, 25
#define NETC_SWT_PORT1_PHY_RESET_PIN RGPIO6, 13
#define NETC_SWT_PORT2_PHY_RESET_PIN RGPIO4, 28
#define NETC_SWT_PORT3_PHY_RESET_PIN RGPIO6, 15

#define PHY_PAGE_SELECT_REG 0x1FU /*!< The PHY page select register. */
#define NETC_SWT_CMD_BD_NUM 1U
/*${macro:end}*/

/*******************************************************************************
 * Prototypes
 ******************************************************************************/
/* Rx buffer memeory type. */

/*******************************************************************************
 * Variables
 ******************************************************************************/
/*${variable:start}*/

/* PHY operation. */
static netc_mdio_handle_t s_emdio_handle;
static phy_rtl8211f_resource_t s_phy_resource[5];
static phy_handle_t s_phy_handle[5];

/* Buffer descriptor resource. */
AT_NONCACHEABLE_SECTION_ALIGN(static netc_rx_bd_t g_rxBuffDescrip[SOEM_PORT_NUM][NETC_RXBD_NUM],
                              NETC_EP_BD_ALIGN);

AT_NONCACHEABLE_SECTION_ALIGN(static uint8_t g_rxDataBuff[SOEM_PORT_NUM][NETC_RXBD_NUM][NETC_EP_RXBUFF_SIZE_ALIGN],
                              NETC_EP_BUFF_SIZE_ALIGN);

AT_NONCACHEABLE_SECTION_ALIGN(static netc_tx_bd_t g_txBuffDescrip[SOEM_PORT_NUM][NETC_RXBD_NUM],
                              NETC_EP_BD_ALIGN);
AT_NONCACHEABLE_SECTION_ALIGN(static uint8_t g_txFrame[SOEM_PORT_NUM][NETC_EP_TXBUFF_SIZE],
                              NETC_EP_BUFF_SIZE_ALIGN);
static netc_tx_frame_info_t g_txDirty[SOEM_PORT_NUM][NETC_RXBD_NUM];

/* ENTC Switch is enabled */
#ifdef NETC_SWT_ENABLED
AT_NONCACHEABLE_SECTION_ALIGN(static netc_cmd_bd_t g_cmdBuffDescrip[NETC_SWT_CMD_BD_NUM], NETC_EP_BD_ALIGN);
struct netc_swt_if_handle_t swt_if_handle = {
    .si = NETC_SWT_SI,
    .cmdBdNum = NETC_SWT_CMD_BD_NUM,
    .g_cmdBuffDescrip = &g_cmdBuffDescrip[0],
};
#endif

#ifdef SOEM_PRIMARY_PORT
#if (SOEM_PRIMARY_PORT == NETC_EP0_PORT)
struct netc_ep_if_port if_pri_port = {
    .rxBdNum = NETC_RXBD_NUM,
    .rxBuffSize = NETC_EP_RXBUFF_SIZE_ALIGN,
    .g_rxBuffDescrip = &g_rxBuffDescrip[0][0],
    .g_rxFrame = &g_rxDataBuff[0][0][0],
    .txBdNum = NETC_TXBD_NUM,
    .g_txBuffDescrip = &g_txBuffDescrip[0][0],
    .g_txFrame = &g_txFrame[0][0],
    .g_txDirty = &g_txDirty[0][0],
    .phy_handle = &s_phy_handle[SOEM_PRIMARY_PORT],
    .si = NETC_EP_SI,
};

#else
struct netc_swt_if_port if_red_port = {
    .hw_port = SOEM_PRIMARY_PORT - NETC_SWT_PORT0,
    .rxBdNum = NETC_RXBD_NUM,
    .rxBuffSize = NETC_EP_RXBUFF_SIZE_ALIGN,
    .g_rxBuffDescrip = &g_rxBuffDescrip[0][0],
    .g_rxFrame = &g_rxDataBuff[0][0][0],
    .txBdNum = NETC_TXBD_NUM,
    .g_txBuffDescrip = &g_txBuffDescrip[0][0],
    .g_txFrame = &g_txFrame[0][0],
    .g_txDirty = &g_txDirty[0][0],
    .phy_handle = &s_phy_handle[SOEM_PRIMARY_PORT],
};

#endif
#endif

#ifdef SOEM_SECONDARY_PORT
#if (SOEM_SECONDARY_PORT == NETC_EP0_PORT)
    .rxBdNum = NETC_RXBD_NUM,
    .rxBuffSize = NETC_EP_RXBUFF_SIZE_ALIGN,
    .g_rxBuffDescrip = &g_rxBuffDescrip[1][0],
    .g_rxFrame = &g_rxDataBuff[1][0][0],
    .txBdNum = NETC_TXBD_NUM,
    .g_txBuffDescrip = &g_txBuffDescrip[1][0],
    .g_txFrame = &g_txFrame[1][0],
    .g_txDirty = &g_txDirty[1][0],
    .phy_handle = &s_phy_handle[SOEM_SECONDARY_PORT],
    .si = NETC_EP_SI,
#else
struct netc_swt_if_port if_red_port = {
    .hw_port = SOEM_SECONDARY_PORT - NETC_SWT_PORT0,
    .rxBdNum = NETC_RXBD_NUM,
    .rxBuffSize = NETC_EP_RXBUFF_SIZE_ALIGN,
    .g_rxBuffDescrip = &g_rxBuffDescrip[1][0],
    .g_rxFrame = &g_rxDataBuff[1][0][0],
    .txBdNum = NETC_TXBD_NUM,
    .g_txBuffDescrip = &g_txBuffDescrip[1][0],
    .g_txFrame = &g_txFrame[1][0],
    .g_txDirty = &g_txDirty[1][0],
    .phy_handle = &s_phy_handle[SOEM_SECONDARY_PORT],
};
#endif
#endif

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
    RGPIO_PinWrite(NETC_EP0_PORT_PHY_RESET_PIN, 0);
    RGPIO_PinWrite(NETC_SWT_PORT0_PHY_RESET_PIN, 0);
    RGPIO_PinWrite(NETC_SWT_PORT1_PHY_RESET_PIN, 0);
    RGPIO_PinWrite(NETC_SWT_PORT2_PHY_RESET_PIN, 0);
    RGPIO_PinWrite(NETC_SWT_PORT3_PHY_RESET_PIN, 0);
    SDK_DelayAtLeastUs(10000, CLOCK_GetFreq(kCLOCK_CpuClk));
    RGPIO_PinWrite(NETC_EP0_PORT_PHY_RESET_PIN, 1);
    RGPIO_PinWrite(NETC_SWT_PORT0_PHY_RESET_PIN, 1);
    RGPIO_PinWrite(NETC_SWT_PORT1_PHY_RESET_PIN, 1);
    RGPIO_PinWrite(NETC_SWT_PORT2_PHY_RESET_PIN, 1);
    RGPIO_PinWrite(NETC_SWT_PORT3_PHY_RESET_PIN, 1);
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

#ifdef SOEM_PRIMARY_PORT
#if (SOEM_PRIMARY_PORT == NETC_EP0_PORT)
    strncpy(soem_port.dev_name, "netc_ep", SOEM_DEV_NAME_MAXLEN);
	soem_port.port_init = netc_ep_init;
	soem_port.port_send = netc_ep_send;
	soem_port.port_recv = netc_ep_recv;
	soem_port.port_close = netc_ep_close;
	soem_port.port_link_status= netc_ep_link_status;
#else
    strncpy(soem_port.dev_name, "netc_swt", SOEM_DEV_NAME_MAXLEN);
    soem_port.port_init = netc_swt_port_init;
	soem_port.port_send = netc_swt_port_send;
	soem_port.port_recv = netc_swt_port_recv;
	soem_port.port_close = netc_swt_port_close;
	soem_port.port_link_status= netc_swt_port_link_status;
#endif
    soem_port.port_pri = &if_pri_port;
    strncpy(soem_port.ifname, SOEM_PRIMARY_PORT_NAME, SOEM_IF_NAME_MAXLEN);
    register_soem_port(&soem_port);
#endif

#ifdef SOEM_SECONDARY_PORT
#if (SOEM_SECONDARY_PORT == NETC_EP0_PORT)
    strncpy(soem_port.dev_name, "netc_ep", SOEM_DEV_NAME_MAXLEN);
 	soem_port.port_init = netc_ep_init;
	soem_port.port_send = netc_ep_send;
	soem_port.port_recv = netc_ep_recv;
	soem_port.port_close = netc_ep_close;
	soem_port.port_link_status= netc_ep_link_status;
#else
    strncpy(soem_port.dev_name, "netc_swt", SOEM_DEV_NAME_MAXLEN);
    soem_port.port_init = netc_swt_port_init;
	soem_port.port_send = netc_swt_port_send;
	soem_port.port_recv = netc_swt_port_recv;
	soem_port.port_close = netc_swt_port_close;
	soem_port.port_link_status= netc_swt_port_link_status;
#endif
    soem_port.port_pri = &if_red_port;
    strncpy(soem_port.ifname, SOEM_SECONDARY_PORT_NAME, SOEM_IF_NAME_MAXLEN);
    register_soem_port(&soem_port);
#endif

#ifdef NETC_SWT_ENABLED
    struct netc_swt_if_port *pri = NULL;
    struct netc_swt_if_port *red = NULL;
#if (defined(SOEM_PRIMARY_PORT) && (SOEM_PRIMARY_PORT != NETC_EP0_PORT))
    pri = &if_pri_port;
#endif
#if (defined(SOEM_SECONDARY_PORT) && (SOEM_SECONDARY_PORT != NETC_EP0_PORT))
    red = &if_red_port;
#endif

    status = soem_netc_swt_init(&swt_if_handle, pri, red);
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
