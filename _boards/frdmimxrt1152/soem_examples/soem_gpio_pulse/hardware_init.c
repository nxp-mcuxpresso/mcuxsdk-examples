/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*${header:start}*/
#include "app.h"
#include "board.h"
#include "fsl_enet.h"
#include "pin_mux.h"
/*${header:end}*/

/*${variable:start}*/
ENET_Type *enet_ports[1] = ENET_PORTS;

#ifdef ENET_1G_PORT
/*! @brief Buffer descriptors should be in non-cacheable region and should be align to "ENET_BUFF_ALIGNMENT". */
AT_NONCACHEABLE_SECTION_ALIGN(static enet_rx_bd_struct_t enet_1g_rxBuffDescrip[ENET_RXBD_NUM], ENET_BUFF_ALIGNMENT);
AT_NONCACHEABLE_SECTION_ALIGN(static enet_tx_bd_struct_t enet_1g_txBuffDescrip[ENET_TXBD_NUM], ENET_BUFF_ALIGNMENT);
AT_NONCACHEABLE_SECTION_ALIGN(static uint8_t enet_1g_rxDataBuff[ENET_RXBD_NUM][ENET_RXBUFF_SIZE], ENET_BUFF_ALIGNMENT);
AT_NONCACHEABLE_SECTION_ALIGN(static uint8_t enet_1g_txDataBuff[ENET_TXBD_NUM][ENET_TXBUFF_SIZE], ENET_BUFF_ALIGNMENT);
#endif

#ifdef ENET_1G_PORT
phy_yt8521_resource_t g_ENET_phy_resource;
/*! @brief PHY interface handle. */
static phy_handle_t g_ENET_phyHandle;
#endif

#ifdef SOEM_PRIMARY_PORT
struct enet_if_port if_pri_port = {
#if (SOEM_PRIMARY_PORT == ENET_1G_PORT)
    .phyHandle = &g_ENET_phyHandle,
    .buffConfig =
        {
            .rxBdNumber      = ENET_RXBD_NUM,
            .txBdNumber      = ENET_TXBD_NUM,
            .rxBuffSizeAlign = ENET_RXBUFF_SIZE,
            .txBuffSizeAlign = ENET_TXBUFF_SIZE,
#if (SOEM_PRIMARY_PORT == ENET_1G_PORT)
            .rxBdStartAddrAlign = &enet_1g_rxBuffDescrip[0],
            .txBdStartAddrAlign = &enet_1g_txBuffDescrip[0],
            .rxBufferAlign      = &enet_1g_rxDataBuff[0][0],
            .txBufferAlign      = &enet_1g_txDataBuff[0][0],
#endif
            .rxMaintainEnable = true,
            .txMaintainEnable = true,
        },
};
#endif
#endif
volatile uint64_t system_time_nsec  = 0;
double system_time_granularity_nsec = 0.0;
uint32_t system_time_systick_last   = 0;
/*${variable:end}*/

/*${function:start}*/

static void ENET_1G_MDIO_Init(void)
{
    (void)CLOCK_EnableClock(s_enetClock[ENET_GetInstance(ENET_1G)]);
    ENET_SetSMI(ENET_1G, ENET_CLOCK_FREQ, false);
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
    phyConfig.phyAddr      = ENET_PHY_ADDRESS;
    phyConfig.ops          = &phyyt8521_ops;
    phyConfig.resource     = &g_ENET_phy_resource;
    phyConfig.autoNeg      = true;

    g_ENET_phy_resource.read  = ENET_1G_MDIO_Read;
    g_ENET_phy_resource.write = ENET_1G_MDIO_Write;

    result = PHY_Init(&g_ENET_phyHandle, &phyConfig);

    return result;
}

void BOARD_InitModuleClock(void)
{
    const clock_sys_pll1_config_t sysPll1Config = {
        .pllDiv2En = true,
    };
    CLOCK_InitSysPll1(&sysPll1Config);
    clock_root_config_t rootCfg = {.mux = 4, .div = 4}; /* Generate 125M root clock. */
    CLOCK_SetRootClock(kCLOCK_Root_Enet2, &rootCfg);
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

/* OSHW: register enet port to SOEM stack */
status_t if_port_init(void)
{
    struct soem_if_port soem_port = {0};

#ifdef SOEM_PRIMARY_PORT
    if_pri_port.base           = enet_ports[SOEM_PRIMARY_PORT];
    if_pri_port.mii_mode       = kENET_RmiiMode;
    if_pri_port.srcClock_Hz    = ENET_CLOCK_FREQ;
    soem_port.port_pri         = &if_pri_port;
    soem_port.port_init        = enet_init;
    soem_port.port_send        = enet_send;
    soem_port.port_recv        = enet_recv;
    soem_port.port_link_status = enet_link_status;
    soem_port.port_close       = enet_close;
    strncpy(soem_port.ifname, SOEM_PRIMARY_PORT_NAME, SOEM_IF_NAME_MAXLEN);
    strncpy(soem_port.dev_name, "enet", SOEM_DEV_NAME_MAXLEN);
    register_soem_port(&soem_port);
#endif

    return kStatus_Success;
};

void BOARD_InitHardware()
{
    /* Hardware Initialization. */
    BOARD_ConfigMPU();
    BOARD_InitBootPins();
    BOARD_Init6524Pins();
    BOARD_InitENET_1GPins();
    BOARD_BootClockRUN();
    BOARD_InitDebugConsole();
    BOARD_InitModuleClock();

    IOMUXC_GPR->GPR5 |= IOMUXC_GPR_GPR5_ENET1G_RGMII_EN_MASK; /* Enable RGMII TX clock output on TX_CLK pad. */

    pcal6524_handle_t handle;

    BOARD_InitPCAL6524(&handle);
    PCAL6524_SetDirection(&handle, (1UL << BOARD_PCAL6524_ETH0_RST_B), kPCAL6524_Output);
    PCAL6524_ClearPins(&handle, (1UL << BOARD_PCAL6524_ETH0_RST_B));
    SDK_DelayAtLeastUs(10000U, CLOCK_GetFreq(kCLOCK_CpuClk));
    PCAL6524_SetPins(&handle, (1UL << BOARD_PCAL6524_ETH0_RST_B));
    SDK_DelayAtLeastUs(150000U, CLOCK_GetFreq(kCLOCK_CpuClk));

    ENET_1G_MDIO_Init();
    ENET_1G_PHY_Init();
}

/*${function:end}*/
