/*
 * Copyright 2022-2026 NXP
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

/*${variable:start}*/
ENET_Type *enet_ports[1] = ENET_PORTS;

#ifdef ENET_PORT_ENABLED
/*! @brief Buffer descriptors should be in non-cacheable region and should be align to "ENET_BUFF_ALIGNMENT". */
AT_NONCACHEABLE_SECTION_ALIGN(static enet_rx_bd_struct_t enet_rxBuffDescrip[ENET_RXBD_NUM], ENET_BUFF_ALIGNMENT);
AT_NONCACHEABLE_SECTION_ALIGN(static enet_tx_bd_struct_t enet_txBuffDescrip[ENET_TXBD_NUM], ENET_BUFF_ALIGNMENT);
AT_NONCACHEABLE_SECTION_ALIGN(static uint8_t enet_rxDataBuff[ENET_RXBD_NUM][ENET_RXBUFF_SIZE], ENET_BUFF_ALIGNMENT);
AT_NONCACHEABLE_SECTION_ALIGN(static uint8_t enet_txDataBuff[ENET_TXBD_NUM][ENET_TXBUFF_SIZE], ENET_BUFF_ALIGNMENT);
#endif

#ifdef ENET_PORT_ENABLED
phy_rtl8211f_resource_t g_ENET_phy_resource;
/*! @brief PHY interface handle. */
static phy_handle_t g_ENET_phyHandle;
#endif

#ifdef SOEM_PRIMARY_PORT
struct enet_if_port if_pri_port = {
#if (SOEM_PRIMARY_PORT == ENET_PORT)
    .phyHandle = &g_ENET_phyHandle,
    .buffConfig =
        {
            .rxBdNumber      = ENET_RXBD_NUM,
            .txBdNumber      = ENET_TXBD_NUM,
            .rxBuffSizeAlign = ENET_RXBUFF_SIZE,
            .txBuffSizeAlign = ENET_TXBUFF_SIZE,
#if (SOEM_PRIMARY_PORT == ENET_PORT)
            .rxBdStartAddrAlign = &enet_rxBuffDescrip[0],
            .txBdStartAddrAlign = &enet_txBuffDescrip[0],
            .rxBufferAlign      = &enet_rxDataBuff[0][0],
            .txBufferAlign      = &enet_txDataBuff[0][0],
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
static void ENET_MDIO_Init(void)
{
    (void)CLOCK_EnableClock(s_enetClock[ENET_GetInstance(ENET1)]);
    ENET_SetSMI(ENET1, ENET_CLOCK_FREQ, false);
}

static status_t ENET_MDIO_Write(uint8_t phyAddr, uint8_t regAddr, uint16_t data)
{
    return ENET_MDIOWrite(ENET1, phyAddr, regAddr, data);
}

static status_t ENET_MDIO_Read(uint8_t phyAddr, uint8_t regAddr, uint16_t *pData)
{
    return ENET_MDIORead(ENET1, phyAddr, regAddr, pData);
}

static status_t ENET_PHY_Init()
{
    status_t result;
    phy_config_t phyConfig = {0};
    phyConfig.phyAddr      = ENET_PHY_ADDRESS;
    phyConfig.ops          = &phyrtl8211f_ops;
    phyConfig.resource     = &g_ENET_phy_resource;
    phyConfig.autoNeg      = true;

    g_ENET_phy_resource.read  = ENET_MDIO_Read;
    g_ENET_phy_resource.write = ENET_MDIO_Write;

    result = PHY_Init(&g_ENET_phyHandle, &phyConfig);

    return result;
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
    if_pri_port.mii_mode       = kENET_RgmiiMode;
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
    BOARD_InitMemory();
    /* Board specific RDC settings */
    BOARD_RdcInit();

    BOARD_InitPins();
    BOARD_BootClockRUN();
    BOARD_InitDebugConsole();

    CLOCK_SetRootDivider(kCLOCK_RootEnetAxi, 1U, 1U);
    CLOCK_SetRootMux(kCLOCK_RootEnetAxi, kCLOCK_EnetAxiRootmuxSysPll2Div4); /* SYSTEM PLL2 divided by 4: 250Mhz */

    CLOCK_SetRootDivider(kCLOCK_RootEnetTimer, 1U, 1U);
    CLOCK_SetRootMux(kCLOCK_RootEnetTimer, kCLOCK_EnetTimerRootmuxSysPll2Div10); /* SYSTEM PLL2 divided by 10: 100Mhz */

    CLOCK_SetRootDivider(kCLOCK_RootEnetRef, 1U, 1U);
    CLOCK_SetRootMux(kCLOCK_RootEnetRef, kCLOCK_EnetRefRootmuxSysPll2Div8); /* SYSTEM PLL2 divided by 8: 125Mhz */

    CLOCK_EnableClock(kCLOCK_Sim_enet);

    gpio_pin_config_t gpio_config = {kGPIO_DigitalOutput, 0, kGPIO_NoIntmode};
    GPIO_PinInit(GPIO4, 2, &gpio_config);
    /* For a complete PHY reset of RTL8211FDI-CG, this pin must be asserted low for at least 10ms. And
     * wait for a further 30ms(for internal circuits settling time) before accessing the PHY register */
    GPIO_WritePinOutput(GPIO4, 2, 0);
    SDK_DelayAtLeastUs(10000, SDK_DEVICE_MAXIMUM_CPU_CLOCK_FREQUENCY);
    GPIO_WritePinOutput(GPIO4, 2, 1);
    SDK_DelayAtLeastUs(30000, SDK_DEVICE_MAXIMUM_CPU_CLOCK_FREQUENCY);

    CLOCK_SetRootMux(kCLOCK_RootGpt1, kCLOCK_GptRootmuxSysPll1Div2); /* Set GPT1 source to SYSTEM PLL1 DIV2 400MHZ */
    CLOCK_SetRootDivider(kCLOCK_RootGpt1, 1U, 4U);                   /* Set root clock to 400MHZ / 4 = 100MHZ */

    ENET_MDIO_Init();
    ENET_PHY_Init();
}

/*${function:end}*/
