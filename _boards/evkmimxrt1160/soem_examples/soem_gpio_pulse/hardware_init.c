/*
 * Copyright 2018-2020,2022-2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*${header:start}*/
#include "app.h"
#include "pin_mux.h"
#include "clock_config.h"
#include "board.h"
#include "fsl_gpio.h"
#include "fsl_iomuxc.h"
#include "fsl_enet.h"
/*${header:end}*/

/*${macro:start}*/
#define NUM_1M      (1000000UL)
#define TIMER_NOTIFY_PERIOD    NUM_1M
#define SOEM_PERIOD 125 /* 125us */

/*${macro:end}*/

/*${variable:start}*/
/*! @brief Buffer descriptors should be in non-cacheable region and should be align to "ENET_BUFF_ALIGNMENT". */
AT_NONCACHEABLE_SECTION_ALIGN(static enet_rx_bd_struct_t g_rxBuffDescrip[SOEM_PORT_NUM][ENET_RXBD_NUM], ENET_BUFF_ALIGNMENT);
AT_NONCACHEABLE_SECTION_ALIGN(static enet_tx_bd_struct_t g_txBuffDescrip[SOEM_PORT_NUM][ENET_TXBD_NUM], ENET_BUFF_ALIGNMENT);

/*! @brief The data buffers can be in cacheable region or in non-cacheable region.
 * If use cacheable region, the alignment size should be the maximum size of "CACHE LINE SIZE" and "ENET_BUFF_ALIGNMENT"
 * If use non-cache region, the alignment size is the "ENET_BUFF_ALIGNMENT".
 */
AT_NONCACHEABLE_SECTION_ALIGN(
    static uint8_t g_rxDataBuff[SOEM_PORT_NUM][ENET_RXBD_NUM][SDK_SIZEALIGN(ENET_RXBUFF_SIZE, ENET_BUFF_ALIGNMENT)],
    ENET_BUFF_ALIGNMENT);
AT_NONCACHEABLE_SECTION_ALIGN(
    static uint8_t g_txDataBuff[SOEM_PORT_NUM][ENET_TXBD_NUM][SDK_SIZEALIGN(ENET_TXBUFF_SIZE, ENET_BUFF_ALIGNMENT)],
    ENET_BUFF_ALIGNMENT);


static enet_buffer_config_t buffConfigPri = {
    ENET_RXBD_NUM,
    ENET_TXBD_NUM,
    SDK_SIZEALIGN(ENET_RXBUFF_SIZE, ENET_BUFF_ALIGNMENT),
    SDK_SIZEALIGN(ENET_TXBUFF_SIZE, ENET_BUFF_ALIGNMENT),
    &g_rxBuffDescrip[0][0],
    &g_txBuffDescrip[0][0],
    &g_rxDataBuff[0][0][0],
    &g_txDataBuff[0][0][0],
    true,
    true,
    NULL,
};

#ifdef SOEM_PRIMARY_PORT
static enet_buffer_config_t buffConfigRed = {
    ENET_RXBD_NUM,
    ENET_TXBD_NUM,
    SDK_SIZEALIGN(ENET_RXBUFF_SIZE, ENET_BUFF_ALIGNMENT),
    SDK_SIZEALIGN(ENET_TXBUFF_SIZE, ENET_BUFF_ALIGNMENT),
    &g_rxBuffDescrip[1][0],
    &g_txBuffDescrip[1][0],
    &g_rxDataBuff[1][0][0],
    &g_txDataBuff[1][0][0],
    true,
    true,
    NULL,
};
#endif

#ifdef ENET_PORT_ENABLED
phy_ksz8081_resource_t g_ENET_phy_resource;
/*! @brief PHY interface handle. */
static phy_handle_t g_ENET_phyHandle;
enet_handle_t g_ENET_handle;
struct enet_if_port enet_if_port = {
    .phyHandle = &g_ENET_phyHandle,
    .base = ENET,
    .g_handle = &g_ENET_handle
};
#endif

#ifdef ENET_1G_PORT_ENABLED
phy_rtl8211f_resource_t g_ENET_1G_phy_resource;
/*! @brief PHY interface handle. */
static phy_handle_t g_ENET_1G_phyHandle;
enet_handle_t g_ENET_1G_handle;
struct enet_if_port enet_port;
struct enet_if_port enet_1G_if_port = {
    .phyHandle = &g_ENET_1G_phyHandle,
    .base = ENET_1G,
    .g_handle = &g_ENET_1G_handle  
};
#endif

volatile uint64_t system_time_nsec = 0;
uint32_t system_time_cycle_nsec = 0;
uint32_t system_time_granularity_nsec = 0;

/*${variable:end}*/

/*${function:start}*/

void IOMUXC_SelectENETClock(void)
{
#ifdef ENET_PORT_ENABLED
    IOMUXC_GPR->GPR4 |= IOMUXC_GPR_GPR4_ENET_REF_CLK_DIR_MASK; /* 50M ENET_REF_CLOCK output to PHY and ENET module. */
    IOMUXC_GPR->GPR4 = ((IOMUXC_GPR->GPR4 &
                        (~(IOMUXC_GPR_GPR4_ENET_REF_CLK_DIR_MASK))) /* Mask bits to zero which are setting */
                        | IOMUXC_GPR_GPR4_ENET_REF_CLK_DIR(0x01U) /* ENET_REF_CLK direction control: 0x01U */
                    );
#endif

#ifdef ENET_1G_PORT_ENABLED
    IOMUXC_GPR->GPR5 |= IOMUXC_GPR_GPR5_ENET1G_RGMII_EN_MASK; /* bit1:iomuxc_gpr_enet_clk_dir
                                                                 bit0:GPR_ENET_TX_CLK_SEL(internal or OSC) */
#endif
}

#ifdef ENET_PORT_ENABLED
static void ENET_MDIO_Init(void)
{
    (void)CLOCK_EnableClock(s_enetClock[ENET_GetInstance(ENET)]);
    ENET_SetSMI(ENET, ENET_CLOCK_FREQ, false);
}

static status_t ENET_MDIO_Write(uint8_t phyAddr, uint8_t regAddr, uint16_t data)
{
    return ENET_MDIOWrite(ENET, phyAddr, regAddr, data);
}

static status_t ENET_MDIO_Read(uint8_t phyAddr, uint8_t regAddr, uint16_t *pData)
{
    return ENET_MDIORead(ENET, phyAddr, regAddr, pData);
}

static status_t ENET_PHY_Init()
{
    status_t result;
    phy_config_t phyConfig = {0};
    phyConfig.phyAddr  = ENET_PHY_ADDRESS;
    phyConfig.ops      = &phyksz8081_ops;
    phyConfig.resource = &g_ENET_phy_resource;
    phyConfig.autoNeg  = true;

    g_ENET_phy_resource.read  = ENET_MDIO_Read;
    g_ENET_phy_resource.write = ENET_MDIO_Write;

    result = PHY_Init(&g_ENET_phyHandle, &phyConfig);

    return result;
}
#endif

#ifdef ENET_1G_PORT_ENABLED
static void ENET_1G_MDIO_Init(void)
{
    (void)CLOCK_EnableClock(s_enetClock[ENET_GetInstance(ENET_1G)]);
    ENET_SetSMI(ENET_1G, ENET_1G_CLOCK_FREQ, false);
}

static status_t ENET_1G_MDIO_Write(uint8_t phyAddr, uint8_t regAddr, uint16_t data)
{
    return ENET_MDIOWrite(ENET_1G, phyAddr, regAddr, data);
}

static status_t ENET_1G_MDIO_Read(uint8_t phyAddr, uint8_t regAddr, uint16_t *pData)
{
    return ENET_MDIORead(ENET_1G, phyAddr, regAddr, pData);
}

static status_t ENET_1G_PHY_Init()
{
    status_t result;
    phy_config_t phyConfig = {0};
    phyConfig.phyAddr  = ENET_1G_PHY_ADDRESS;
    phyConfig.ops      = &phyrtl8211f_ops;
    phyConfig.resource = &g_ENET_1G_phy_resource;
    phyConfig.autoNeg  = true;

    g_ENET_1G_phy_resource.read  = ENET_1G_MDIO_Read;
    g_ENET_1G_phy_resource.write = ENET_1G_MDIO_Write;

    result = PHY_Init(&g_ENET_1G_phyHandle, &phyConfig);

    return result;
}
#endif

void BOARD_InitModuleClock(void)
{
    clock_root_config_t rootCfg;
    const clock_sys_pll1_config_t sysPll1Config = {
        .pllDiv2En = true,
    };
    CLOCK_InitSysPll1(&sysPll1Config);

#ifdef ENET_PORT_ENABLED
    rootCfg.mux = 4;
    rootCfg.div = 10; /* Generate 50M root clock. */
    CLOCK_SetRootClock(kCLOCK_Root_Enet1, &rootCfg);
#endif

#ifdef ENET_1G_PORT_ENABLED
    rootCfg.mux = 4;
    rootCfg.div = 4; /* Generate 125M root clock. */
    CLOCK_SetRootClock(kCLOCK_Root_Enet2, &rootCfg);
#endif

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

    uint8_t macAddr[6] = { 0x02, 0x03, 0x04, 0x05, 0x06, 0x07 };

    enet_config_t config;

    /* Get default configuration 100M RMII. */
    ENET_GetDefaultConfig(&config);
    config.miiSpeed  = kENET_MiiSpeed100M;
    config.miiDuplex = kENET_MiiFullDuplex;
    config.miiMode   = kENET_RgmiiMode;
    config.ringNum   = 1;

#ifdef SOEM_PRIMARY_PORT
#if (SOEM_PRIMARY_PORT == ENET_PORT)
    status = ENET_Init(ENET, &g_ENET_handle, &config, &buffConfigPri, &macAddr[0], ENET_CLOCK_FREQ);
    ENET_ActiveRead(ENET);
    soem_port.port_pri = &enet_if_port;
#elif (SOEM_PRIMARY_PORT == ENET_1G_PORT)
    status = ENET_Init(ENET_1G, &g_ENET_handle, &config, &buffConfigPri, &macAddr[0], ENET_1G_CLOCK_FREQ);
    ENET_ActiveRead(ENET_1G);
    soem_port.port_pri = &enet_1G_if_port;
#endif

    soem_port.port_init = enet_init;
    soem_port.port_send = enet_send;
    soem_port.port_recv = enet_recv;
    soem_port.port_link_status = enet_link_status;
    soem_port.port_close = enet_close;
    strncpy(soem_port.ifname, SOEM_PRIMARY_PORT_NAME, SOEM_IF_NAME_MAXLEN);
    strncpy(soem_port.dev_name, "enet", SOEM_DEV_NAME_MAXLEN);
    register_soem_port(&soem_port);
#endif

#ifdef SOEM_SECONDARY_PORT
    macAddr[0] = 0x06;
#if (SOEM_SECONDARY_PORT == ENET_PORT)
    status = ENET_Init(ENET, &g_ENET_handle, &config, &buffConfigRed, &macAddr[0], ENET_CLOCK_FREQ);
    ENET_ActiveRead(ENET);
    soem_port.port_pri = &enet_if_port;
#elif (SOEM_SECONDARY_PORT == ENET_1G_PORT)
    status = ENET_Init(ENET_1G, &g_ENET_handle, &config, &buffConfigRed, &macAddr[0], ENET_1G_CLOCK_FREQ);
    ENET_ActiveRead(ENET_1G);
    soem_port.port_pri = &enet_1G_if_port;
#endif
    
    soem_port.port_init = enet_init;
    soem_port.port_send = enet_send;
    soem_port.port_recv = enet_recv;
    soem_port.port_link_status = enet_link_status;
    soem_port.port_close = enet_close;
    strncpy(soem_port.ifname, SOEM_SECONDARY_PORT_NAME, SOEM_IF_NAME_MAXLEN);
    strncpy(soem_port.dev_name, "enet", SOEM_DEV_NAME_MAXLEN);
    register_soem_port(&soem_port);
#endif
    return status; //kStatus_Success;
};

void BOARD_InitHardware()
{
    BOARD_ConfigMPU();
    BOARD_InitPins();
    BOARD_BootClockRUN();
    BOARD_InitDebugConsole();
    BOARD_InitModuleClock();
    IOMUXC_SelectENETClock();

#ifdef ENET_PORT_ENABLED
    BOARD_ENET_Pins();
    ENET_MDIO_Init();
    ENET_PHY_Init();
#endif

#ifdef ENET_1G_PORT_ENABLED
    BOARD_ENET_1G_Pins();
    ENET_1G_MDIO_Init();
    ENET_1G_PHY_Init();
#endif

}

/*${function:end}*/
