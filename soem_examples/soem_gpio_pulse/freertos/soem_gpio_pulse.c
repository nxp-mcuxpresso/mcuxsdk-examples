/*
 * Copyright 2016-2026 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*******************************************************************************
 * Includes
 ******************************************************************************/
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include "app.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/
#define RT_TASK_STACK_SIZE  4096
#define CYCLE_PERIOD_NS    1000000                     // 1ms
#define LED_DISPLAY_PERIOD 500000000 / CYCLE_PERIOD_NS // 1Hz frequency
#define PDO_TIMEOUT       0U      // Non-block
/*******************************************************************************
 * Variables
 ******************************************************************************/
static char IOmap[100];

static bool Running = 0;
static StackType_t IdleTaskStack[configMINIMAL_STACK_SIZE];
static StaticTask_t IdleTaskTCB;

static StackType_t TimerTaskStacj[configMINIMAL_STACK_SIZE];
static StaticTask_t TimerTaskTCB;

static StaticTask_t xTaskBuffer;
static TaskHandle_t rt_task = NULL;
static StackType_t rt_task_stack[RT_TASK_STACK_SIZE];

/*******************************************************************************
 * Prototypes
 ******************************************************************************/

/*******************************************************************************
 * Code
 ******************************************************************************/

void vApplicationGetIdleTaskMemory(StaticTask_t **ppxIdleTaskTCBBuffer,
                                   StackType_t **ppxIdleTaskStackBuffer,
                                   configSTACK_DEPTH_TYPE *pulIdleTaskStackSize)
{
    *ppxIdleTaskTCBBuffer   = &IdleTaskTCB;
    *ppxIdleTaskStackBuffer = &IdleTaskStack[0];
    *pulIdleTaskStackSize   = configMINIMAL_STACK_SIZE;
}

void vApplicationGetTimerTaskMemory(StaticTask_t **ppxTimerTaskTCBBuffer,
                                    StackType_t **ppxTimerTaskStackBuffer,
                                    uint32_t *pulTimerTaskStackSize)
{
    *ppxTimerTaskTCBBuffer   = &TimerTaskTCB;
    *ppxTimerTaskStackBuffer = &TimerTaskStacj[0];
    *pulTimerTaskStackSize   = configMINIMAL_STACK_SIZE;
}

void wakeup_rt_task(void)
{
    BaseType_t xHigherPriorityTaskWoken;
    if (rt_task && Running)
    {
        xHigherPriorityTaskWoken = pdFALSE;
        vTaskNotifyGiveFromISR(rt_task, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

int network_port_init(void)
{
/* initialise SOEM, and if_port */
#ifdef SOEM_SECONDARY_PORT
    if (!ec_init_redundant(SOEM_PRIMARY_PORT_NAME, SOEM_SECONDARY_PORT_NAME))
    {
        PRINTF("ec_init_redundent failed on primary port: %s secondary port: %s succeeded.\r\n", SOEM_PRIMARY_PORT_NAME,
               SOEM_SECONDARY_PORT_NAME);
        return -1;
    }
    else
    {
        PRINTF("ec_init_redundent succeeded on primary port: %s secondary port: %s succeeded.\r\n",
               SOEM_PRIMARY_PORT_NAME, SOEM_SECONDARY_PORT_NAME);
    }
#else
    if (!ec_init(SOEM_PRIMARY_PORT_NAME))
    {
        PRINTF("ec_init failed on %s .\r\n", SOEM_PRIMARY_PORT_NAME);
        return -1;
    }
    else
    {
        PRINTF("ec_init succeeded on %s .\r\n", SOEM_PRIMARY_PORT_NAME);
    }
#endif
    return 0;
}

int network_port_link_detect(void)
{
    ec_opt *port_opt;
#ifdef SOEM_SECONDARY_PORT
    port_opt = &ecx_context.port->port_opt[0];
    if (port_opt->port_link_status(port_opt->port_pri))
    {
        return 1;
    }

    port_opt = &ecx_context.port->port_opt[1];
    if (port_opt->port_link_status(port_opt->port_pri))
    {
        return 1;
    }
#else
    port_opt = &ecx_context.port->port_opt[0];
    if (port_opt->port_link_status(port_opt->port_pri))
    {
        return 1;
    }
#endif
    return 0;
}

void control_task(void *arg)
{
    int expectedWKC;
    volatile int wkc;
    uint8_t toggle              = 0x55;
    uint32_t count              = 0;
    const TickType_t xBlockTime = pdMS_TO_TICKS(100);

    if (ec_config_init(FALSE) > 0)
    {
        PRINTF("%d slaves found and configured.\r\n", ec_slavecount);
        ec_configdc();
        ec_config_map(&IOmap);

        PRINTF("Slaves mapped, state to SAFE_OP.\r\n");
        /* wait for all slaves to reach SAFE_OP state */
        ec_statecheck(0, EC_STATE_SAFE_OP, EC_TIMEOUTSTATE * 4);
        PRINTF("segments : %d : %d %d %d %d\r\n", ec_group[0].nsegments, ec_group[0].IOsegment[0],
               ec_group[0].IOsegment[1], ec_group[0].IOsegment[2], ec_group[0].IOsegment[3]);

        PRINTF("Request operational state for all slaves\r\n");
        expectedWKC = (ec_group[0].outputsWKC * 2) + ec_group[0].inputsWKC;
        PRINTF("Calculated workcounter %d\r\n", expectedWKC);
        ec_slave[0].state = EC_STATE_OPERATIONAL;
        /* send one valid process data to make outputs in slaves happy*/
        ec_send_processdata();
        ec_receive_processdata(EC_TIMEOUTRET);
        /* request OP state for all slaves */
        ec_writestate(0);

        /* request OP state for all slaves */
        ec_slave[0].state = EC_STATE_OPERATIONAL;
        ec_writestate(0);

        /* send one valid process data to make outputs in slaves happy*/
        ec_send_processdata();
        Running = 1;
        while (Running)
        {
            wkc = ec_receive_processdata(PDO_TIMEOUT);
            if (wkc >= expectedWKC)
            {
                *(ec_slave[2].outputs) = toggle;
                count++;
                if (count == LED_DISPLAY_PERIOD)
                {
                    toggle = ~toggle;
                    count  = 0;
                }
            }

            /* SOEM transmit data */
            ec_send_processdata();
            ulTaskNotifyTake(pdFALSE, xBlockTime);
        }
    }
    else
    {
        /* stop SOEM, close ports */
        ec_close();
        PRINTF("ec_config failed.\r\n");
    }
}

/*!
 * @brief Main function
 */
int main(void)
{
    BOARD_InitHardware();

    PRINTF("Start the soem_gpio_pulse FreeRTOS example...\r\n");
    system_time_init(configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY, CYCLE_PERIOD_NS);
    if_port_init();

    if (network_port_init() < 0)
    {
        PRINTF("Network ports initialization failed.\r\n");
        return -1;
    }

    while (!network_port_link_detect()); // Waiting until the link is up on at least one network port
    SDK_DelayAtLeastUs(2000000, SDK_DEVICE_MAXIMUM_CPU_CLOCK_FREQUENCY);

    rt_task = xTaskCreateStatic(/* The function that implements the task. */
                                control_task, "RT_task", RT_TASK_STACK_SIZE, NULL, configMAX_PRIORITIES - 1,
                                rt_task_stack, &xTaskBuffer);
    vTaskStartScheduler();
    return 0;
}
