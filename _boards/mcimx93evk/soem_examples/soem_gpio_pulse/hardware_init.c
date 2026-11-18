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
    TPM_ClearStatusFlags(SYSTEM_TIMER, kTPM_TimeOverflowFlag);
    wakeup_rt_task();
    SDK_ISR_EXIT_BARRIER;
}

void system_time_init(uint32_t priority, uint32_t cyclePeriod_nsec)
{
    tpm_config_t tpmInfo;
    TPM_GetDefaultConfig(&tpmInfo);

    /* TPM clock divide */
    tpmInfo.prescale = TPM_CalculateCounterClkDiv(SYSTEM_TIMER, 1000000000U / cyclePeriod_nsec, SYSTEM_TIMER_CLK_FREQ);
    ;

    /* Initialize TPM module */
    TPM_Init(SYSTEM_TIMER, &tpmInfo);

    /* Set timer period */
    TPM_SetTimerPeriod(SYSTEM_TIMER,
                       USEC_TO_COUNT(cyclePeriod_nsec / 1000, SYSTEM_TIMER_CLK_FREQ / (1U << tpmInfo.prescale)));

    TPM_EnableInterrupts(SYSTEM_TIMER, kTPM_TimeOverflowInterruptEnable);

    /* Enable at the Interrupt */
    EnableIRQ(SYSTEM_TIMER_IRQ_ID);
    TPM_StartTimer(SYSTEM_TIMER, kTPM_SystemClock);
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
    /* Hardware Initialization. */
    /* clang-format off */
    /* enetClk 250MHz */
    const clock_root_config_t enetClkCfg = {
        .clockOff = false,
	.mux = kCLOCK_WAKEUPAXI_ClockRoot_MuxSysPll1Pfd0, // 1000MHz
	.div = 4
    };

    /* enetRefClk 250MHz (For 125MHz TX_CLK ) */
    const clock_root_config_t enetRefClkCfg = {
        .clockOff = false,
	.mux = kCLOCK_ENETREF_ClockRoot_MuxSysPll1Pfd0Div2, // 500MHz
	.div = 2
    };

    const clock_root_config_t lpi2cClkCfg = {
        .clockOff = false,
	.mux = 0, // 24MHz oscillator source
	.div = 1
    };
    /* clang-format on */

    const clock_root_config_t tpmClkCfg = {.clockOff = false,
                                           .mux      = 0, /* 24MHz oscillator source */
                                           .div      = 1};

    /* Hardware Initialization. */
    BOARD_ConfigMPU();
    BOARD_InitBootPins();
    BOARD_BootClockRUN();
    BOARD_InitDebugConsole();

    CLOCK_SetRootClock(kCLOCK_Root_WakeupAxi, &enetClkCfg);
    CLOCK_SetRootClock(kCLOCK_Root_EnetRef, &enetRefClkCfg);
    CLOCK_EnableClock(kCLOCK_Enet1);
    CLOCK_SetRootClock(BOARD_PCAL6524_I2C_CLOCK_ROOT, &lpi2cClkCfg);
    CLOCK_EnableClock(kCLOCK_Lpi2c2);
    CLOCK_SetRootClock(kCLOCK_Root_Tpm2, &tpmClkCfg);
    CLOCK_EnableClock(kCLOCK_Tpm2);

    /* For a complete PHY reset of RTL8211FDI-CG, this pin must be asserted low for at least 10ms. And
     * wait for a further 30ms(for internal circuits settling time) before accessing the PHY register */
    pcal6524_handle_t handle;
    BOARD_InitPCAL6524(&handle);
    PCAL6524_SetDirection(&handle, (1 << BOARD_PCAL6524_ENET2_NRST), kPCAL6524_Output);
    PCAL6524_ClearPins(&handle, (1 << BOARD_PCAL6524_ENET2_NRST));
    SDK_DelayAtLeastUs(10000, SDK_DEVICE_MAXIMUM_CPU_CLOCK_FREQUENCY);
    PCAL6524_SetPins(&handle, (1 << BOARD_PCAL6524_ENET2_NRST));
    SDK_DelayAtLeastUs(30000, SDK_DEVICE_MAXIMUM_CPU_CLOCK_FREQUENCY);

    ENET_MDIO_Init();
    ENET_PHY_Init();
}

/*${function:end}*/
