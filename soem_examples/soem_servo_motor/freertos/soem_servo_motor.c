/*
 * Copyright (c) 2015, Freescale Semiconductor, Inc.
 * Copyright 2016-2026 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*******************************************************************************
 * Includes
 ******************************************************************************/
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

#include "cia402.h"
#include "servo.h"
#include "err_def.h"
#include "axis_nc.h"
#include "trapezoidal_profile.h"
#include "asda_b3.h"
#include "hcfa_x3e.h"
#include "Inovance_sv680.h"
#include "nxp_servo.h"
#include "app.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/
#define CYCLE_PERIOD_NS    2000000 // 2ms
#define PDO_TIMEOUT        0U      // Non-block
#define TRAPE_PLANNER_NUM  2       // At least two planners are required.
#define MOVE_TIME_MS       1000    // 1 second
#define AXES_NUM           2
#define RT_TASK_STACK_SIZE 2048
/*******************************************************************************
 * Variables
 ******************************************************************************/

int32_t position_points[][AXES_NUM] = { // Unit is degree
    {270, 270}, {180, 180}, {-180, -180}, {180, 180}, {-45, -45}, {-45, -45}, {180, 180}};

struct servo_t servo[] = {{.slave_index = 0,
                           .VendorId    = sv680_VendorId,
                           .period      = CYCLE_PERIOD_NS,
                           .ProductId   = sv680_ProductId,
                           .PO2SOconfig = sv680_PO2SOconfig,
                           .axes_num    = sv680_alex_num,
                           .resolutions = {sv680_resolution}},

                          {.slave_index = 1,
                           .VendorId    = sv680_VendorId,
                           .period      = CYCLE_PERIOD_NS,
                           .ProductId   = sv680_ProductId,
                           .PO2SOconfig = sv680_PO2SOconfig,
                           .axes_num    = sv680_alex_num,
                           .resolutions = {sv680_resolution}}};
static char IOmap[200];

bool all_axes_enabled = true;
bool all_slave_OP     = true;
bool loop_start       = false;
int expectedWKC;
volatile int wkc;

static StackType_t IdleTaskStack[configMINIMAL_STACK_SIZE];
static StaticTask_t IdleTaskTCB;

static StackType_t TimerTaskStack[configMINIMAL_STACK_SIZE];
static StaticTask_t TimerTaskTCB;

static TaskHandle_t rt_task = NULL;
static StaticTask_t rt_task_xTaskBuffer;
static StackType_t rt_task_stack[RT_TASK_STACK_SIZE];

static StaticTask_t main_task_xTaskBuffer;
static StackType_t main_task_stack[RT_TASK_STACK_SIZE];

/*******************************************************************************
 * Prototypes
 ******************************************************************************/

/*******************************************************************************
 * Code
 ******************************************************************************/

int MoveAllAxisToInTime(int32_t *target_pos, int axes_num)
{
    int ret = 0;
    for (int i = 0; i < axes_num; i++)
    {
        //	while(isTrajPlannerFull(&axis_list[i].axis_nc));
        if ((ret = axis_nc_MoveToPositionInTime(&axis_list[i].axis_nc, target_pos[i], MOVE_TIME_MS)) < 0)
        {
            if (ret == -ERR_TRAJ_FULL)
            {
                return ret;
            }
            else if (ret == -ERR_TRAJ_TARGET_UNREACHABLE)
            {
                PRINTF("ERR: axis:%d Target position %d is unreachable in %dms\r\n", i, target_pos[i], MOVE_TIME_MS);
                return ret;
            }
            else if (ret == -ERR_TRAJ_EXCEED_MAX_VELOCITY)
            {
                PRINTF("ERR: axis:%d The peak velocity will exceed the vmax to reach target %d in %dms\r\n", i,
                       target_pos[i], MOVE_TIME_MS);
                return ret;
            }
        }
    }
    return ret;
}

void MoveAllAxisToZero(int axes_num)
{
    int ret            = 0;
    uint32_t move_time = MOVE_TIME_MS;
    int i              = 0;
    while (1)
    {
        if ((ret = axis_nc_MoveToPositionInTime(&axis_list[i].axis_nc, 0, move_time)) < 0)
        {
            if (ret == -ERR_TRAJ_FULL)
            {
                PRINTF("Warr axis:%d Traj_planner is full\r\n", i);
            }
            else if (ret == -ERR_TRAJ_TARGET_UNREACHABLE || ret == -ERR_TRAJ_EXCEED_MAX_VELOCITY)
            {
                move_time += MOVE_TIME_MS; // Add movement time.
            }
        }
        else
        {
            i++;
            if (i == axes_num)
            {
                return;
            }
            move_time = MOVE_TIME_MS;
        }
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

void main_task(void *arg)
{
    TickType_t xLastWakeTime;

    /* Initialize with current tick count */
    xLastWakeTime = xTaskGetTickCount();

    if (ec_config_init(FALSE) <= 0)
    {
        PRINTF("EtherCAT network scanning failed.\r\n");
        return;
    }

    PRINTF("%d slaves found and configured.\r\n", ec_slavecount);
    if (ec_slavecount < sizeof(servo) / sizeof(struct servo_t))
    {
        PRINTF("The number of scanned servo does not match the configed value.\r\n");
        return;
    }

    /*  Called when all slaves are in Init or Pre-op status */
    if (servo_init(servo, sizeof(servo) / sizeof(struct servo_t)) < 0)
    {
        PRINTF("The servo config failed.\r\n");
        return;
    }

    ec_configdc();
    for (int i = 0; i < sizeof(servo) / sizeof(struct servo_t); i++)
    {
        if (servo[i].slave->hasdc > 0)
        {
            ec_dcsync0(servo[i].slave_index + 1, TRUE, CYCLE_PERIOD_NS, CYCLE_PERIOD_NS * 3);
        }
    }

    ec_config_map(&IOmap);

    ec_statecheck(0, EC_STATE_SAFE_OP, EC_TIMEOUTSTATE * 4);
    /* wait for all slaves to reach SAFE_OP state */

    if (ec_statecheck(0, EC_STATE_SAFE_OP, EC_TIMEOUTSTATE * 4) != EC_STATE_SAFE_OP)
    {
        ec_readstate();
        for (int i = 1; i <= ec_slavecount; i++)
        {
            if ((ec_slave[i].state & 0xF) != EC_STATE_SAFE_OP)
            {
                PRINTF("Slave %d state=0x%02x\r\n", i, ec_slave[i].state);
            }
        }
        return;
    }

    /*  Called after PDO Mapping */
    for (int i = 0; i < axesNumber(); i++)
    {
        if (!cia402_axis_init(&axis_list[i]))
        {
            PRINTF("The CiA402 axie %d initialization failed.\r\n", 1);
            return;
        }
    }

    // vmax = 360 * 4,  4 revolutions per sencod.
    // accel = 360,     The increase of the velocity is 1 revolution per sencod.
    // decel = 360,     The decrease of the velocity is 1 revolution per sencod.
    // ratio = 360      Conversion ratio to one revolution to one degree.
    for (int i = 0; i < axesNumber(); i++)
    {
        axis_nc_init(&axis_list[i], 360 * 10, 360 * 4, 360 * 4, 360);
    }

    for (int i = 0; i < axesNumber(); i++)
    {
        if (trape_planner_init(&axis_list[i].axis_nc, TRAPE_PLANNER_NUM) < 0)
        {
            PRINTF("trape_planner initialization failed.\r\n");
            return;
        }
    }

    PRINTF("Request operational state for all slaves\r\n");

    expectedWKC = (ec_group[0].outputsWKC * 2) + ec_group[0].inputsWKC;
    PRINTF("Expected WKC %d\r\n", expectedWKC);

    /* request OP state for all slaves */
    ec_slave[0].state = EC_STATE_OPERATIONAL;
    /* send one valid process data to make outputs in slaves happy*/
    ec_send_processdata();
    ec_receive_processdata(5000);
    ec_writestate(0);

    for (int i = 0; i < 2000; i++)
    {
        ec_send_processdata();
        ec_receive_processdata(500);
        ec_statecheck(0, EC_STATE_OPERATIONAL, CYCLE_PERIOD_NS / 1000);
        if (ec_slave[0].state == EC_STATE_OPERATIONAL)
        {
            break;
        }
    }

    if (ec_slave[0].state != EC_STATE_OPERATIONAL)
    {
        PRINTF("At least one slave is not in the OP state\n");
        return;
    }

    all_slave_OP     = true;
    all_axes_enabled = false;
    loop_start       = true;

    PRINTF("All slaves in the OP state\r\n");
    MoveAllAxisToZero(axesNumber());

    int point_index = 0;
    int ret         = 0;
    while (1)
    {
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(10));

        if (all_slave_OP == false) {
            ec_group[0].docheckstate = FALSE;
            ec_readstate();
            for (int slave = 1; slave <= ec_slavecount; slave++) {
                PRINTF("Checking slave %d: state=%d\r\n", slave, ec_slave[slave].state);
                if ((ec_slave[slave].group == 0) && (ec_slave[slave].state != EC_STATE_OPERATIONAL)) {
                    ec_group[0].docheckstate = TRUE;
                    switch (ec_slave[slave].state) {
                        case EC_STATE_SAFE_OP + EC_STATE_ERROR:
                            PRINTF("ERROR : slave %d is in SAFE_OP + ERROR, attempting ack.\r\n", slave);
                            ec_slave[slave].state = (EC_STATE_SAFE_OP + EC_STATE_ACK);
                            ec_writestate(slave);
                            break;
                        case EC_STATE_SAFE_OP:
                            PRINTF("WARNING : slave %d is in SAFE_OP, change to OPERATIONAL.\r\n", slave);
                            ec_slave[slave].state = EC_STATE_OPERATIONAL;
                            ec_writestate(slave);
                            break;
                        default:
                            if (ec_slave[slave].state > EC_STATE_NONE) {
                                if (ec_reconfig_slave(slave, 10000)) {
                                    ec_slave[slave].islost = FALSE;
                                    PRINTF("MESSAGE : slave %d reconfigured\r\n",slave);
                                }
                            } else if (!ec_slave[slave].islost) {
                                /* re-check state */
                                ec_statecheck(slave, EC_STATE_OPERATIONAL, 10000);
                                if (ec_slave[slave].state == EC_STATE_NONE) {
                                    ec_slave[slave].islost = TRUE;
                                    PRINTF("ERROR : slave %d lost\r\n",slave);
                                }
                            }
                            break;
                    }
                }
            }
            ec_statecheck(0, EC_STATE_OPERATIONAL, CYCLE_PERIOD_NS / 1000);
            if (ec_slave[0].state == EC_STATE_OPERATIONAL) {
                PRINTF("All slaves are in OPERATIONAL state.\r\n");
                all_slave_OP = true;
            }
        }

        PRINTF("Index: %2d: ", point_index);
        for (int j = 0; j < axesNumber(); j++)
        {
            struct axis_t *axis = &axis_list[j];
            PRINTF("axis%d: p=%-6d v=%-6d", j, axis->current_position / axis->axis_nc.scale,
                   axis->current_velocity / axis->axis_nc.scale);
        }
        PRINTF("\r\n");

        if ((ret = MoveAllAxisToInTime(&position_points[point_index][0], axesNumber())) < 0)
        {
            if (ret == -ERR_TRAJ_FULL)
            {
                continue;
            }
            else
            {
                return;
            }
        }

        point_index++;
        if (point_index >= sizeof(position_points) / axesNumber() / sizeof(int32_t))
        {
            point_index = 0;
        }
    }
}

void PDO_exchage_task(void *arg)
{
    int i;
    const TickType_t xBlockTime = pdMS_TO_TICKS(100);
    int axes_num;
    while (1)
    {
        axes_num = axesNumber();
        if (loop_start && axes_num > 0)
        {
            wkc = ec_receive_processdata(PDO_TIMEOUT);

            /* Wait for all axes enabled. */
            if (all_axes_enabled == false)
            {
                for (i = 0; i < axes_num; i++)
                {
                    if (cia402_axis_enable(&axis_list[i]) == false)
                    {
                        all_axes_enabled = false;
                        break;
                    }
                }

                if (i == axes_num)
                {
                    all_axes_enabled = true;
                }
            }

            if (wkc >= expectedWKC)
            {
                if (all_axes_enabled == true)
                {
                    /* servo motor application processing code */
                    for (i = 0; i < axes_num; i++)
                    {
                        axis_list[i].current_velocity = PDO_read_actual_velocity(&axis_list[i]);
                        axis_list[i].current_position = PDO_read_actual_position(&axis_list[i]);

                        int32_t pos = axis_nc_set_point(&axis_list[i].axis_nc);
                        PDO_write_targe_position(&axis_list[i], pos);
                    }
                }
            } else {
                all_slave_OP = false;
                all_axes_enabled = false;
                /* SOEM transmit data */
            }
            ec_send_processdata();
        }
        ulTaskNotifyTake(pdFALSE, xBlockTime);
    }
}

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
    *ppxTimerTaskStackBuffer = &TimerTaskStack[0];
    *pulTimerTaskStackSize   = configMINIMAL_STACK_SIZE;
}

void wakeup_rt_task(void)
{
    BaseType_t xHigherPriorityTaskWoken;

    if (rt_task && loop_start)
    {
        xHigherPriorityTaskWoken = pdFALSE;
        vTaskNotifyGiveFromISR(rt_task, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

/*!
 * @brief Main function
 */
int main(void)
{
    BOARD_InitHardware();

    PRINTF("Start the soem_servo FreeRTOS example...\r\n");

    system_time_init(configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY, CYCLE_PERIOD_NS);
    if_port_init();

    if (network_port_init() < 0)
    {
        PRINTF("Network ports initialization failed.\r\n");
        return -1;
    }

    while (!network_port_link_detect())
        ; // Waiting until the link is up on at least one network port
    SDK_DelayAtLeastUs(1000000, SDK_DEVICE_MAXIMUM_CPU_CLOCK_FREQUENCY);

    rt_task = xTaskCreateStatic(/* The function that implements the task. */
                                PDO_exchage_task, "RT_task", RT_TASK_STACK_SIZE, NULL, configMAX_PRIORITIES - 1,
                                rt_task_stack, &rt_task_xTaskBuffer);

    xTaskCreateStatic(/* The function that implements the task. */
                      main_task, "main_task", RT_TASK_STACK_SIZE, NULL, configMAX_PRIORITIES - 2, main_task_stack,
                      &main_task_xTaskBuffer);

    vTaskStartScheduler();
    return 0;
}
