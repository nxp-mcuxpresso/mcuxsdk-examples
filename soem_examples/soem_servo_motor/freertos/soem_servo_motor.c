/*
 * Copyright (c) 2015, Freescale Semiconductor, Inc.
 * Copyright 2016-2025 NXP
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
#include "app.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/
#define CYCLE_PERIOD_NS 5000000 // 5ms

#define asda_b3_VendorId 0x000001dd
#define asda_b3_ProductId 0x00006080
#define asda_b3_resolution 0xFFFFFF // 2^24bits Pulses per motor revolution

#define hcfa_x3e_VendorId 0x000116c7
#define hcfa_x3e_ProductId 0x003E0402
#define hcfa_x3e_resolution 0x1FFFF // 2^17bits Pulses per motor revolution

#define sv680_VendorId 0x00100000
#define sv680_ProductId 0x000c0116
#define sv680_resolution 0x3FFFFFF // 2^26bits Pulses per motor revolution

#define nxp_VendorId 0x00000CC2
#define nxp_ProductId 0x00000002

/* The number of EtherCAT slaves in the network. */
#define MAX_SERVO 	2
/* Total number of motor axes in the network. */
#define MAX_AXIS 	2

#define EC_TIMEOUTMON 500
#define RT_TASK_STACK_SIZE 1024

/*******************************************************************************
 * Variables
 ******************************************************************************/
struct servo_t servo[MAX_SERVO] = {
	{
		.slave_index = 0,  // the position EtherCAT slave in the network.
		.VendorId = sv680_VendorId,
		.ProductId = sv680_ProductId ,
		.axes_num = 1 // the number of motor axes in this EtherCAT servo.
	},
	{
		.slave_index = 1,
		.VendorId = hcfa_x3e_VendorId,
		.ProductId = hcfa_x3e_ProductId,
		.axes_num = 1
	}
};

struct axis_t axis[MAX_AXIS];
/*
* The scale value indicates how many encoder counts increase for each degree of rotation.
* For example, if a encoder has a 16-bit resolution, meaning they provide 65,536 counts per revolution.
* Therefore, the scale value can be calculated as 65,536 counts divided by 360 degrees, which is approximately
* 182 counts per degree.
*/

static char *tp[MAX_AXIS] = {
// sv680, Scale = sv680_resolution / 360
"Cyclic=1; Scale=186414; Bias=0; Accel=8; Decel=8; Max_speed=3600; TpArrays=[(0:2000),(270:1000),(270:2000),(180:1000),(180:2000),(0:1000),(0:2000),(0:1000)];",
// hcfa_x3e, Scale = hcfa_x3e_resolution / 360
"Cyclic=1; Scale=364 ; Bias=0; Accel=8; Decel=8; Max_speed=3600; TpArrays=[(0:2000),(270:1000),(270:2000),(180:1000),(180:2000),(0:1000),(0:2000),(0:1000)];",
};

static char IOmap[200];

static bool Running = false;
static StackType_t IdleTaskStack[configMINIMAL_STACK_SIZE];
static StaticTask_t IdleTaskTCB;

static StackType_t TimerTaskStacj[configMINIMAL_STACK_SIZE];
static StaticTask_t TimerTaskTCB;

static TaskHandle_t rt_task = NULL;
static StaticTask_t xTaskBuffer;
static StackType_t rt_task_stack[RT_TASK_STACK_SIZE];

/*******************************************************************************
 * Prototypes
 ******************************************************************************/

/*******************************************************************************
 * Code
 ******************************************************************************/

static int servo_config_init(struct servo_t *svo, struct axis_t *ax)
{
	int axes_num = 0;
	int i, j, z = 0;
	int ec_index = 0;

	for (i = 0; i < MAX_SERVO; i++) {
		if (svo[i].slave_index >= ec_slavecount) {
			PRINTF("Invalid salve index for servo %d\r\n", i);
			return -1;
		}
		axes_num += svo[i].axes_num;
	}

	if (axes_num > MAX_SERVO) {
		PRINTF("The configured number of axes(%d) exceeds MAX_SERVO(%d).\r\n", axes_num, MAX_SERVO);
		return -1;
	}

	for (i = 0; i < MAX_SERVO; i++) {
		for (j = 0; j < svo[i].axes_num; j++) {
			ax[z].servo = svo + i;
			ax[z].axis_offset = j;
			z++;
		}
	}

	for (i = 0; i < MAX_SERVO; i++) {
		ec_index = servo[i].slave_index + 1;
		if (ec_slave[ec_index].eep_man != servo[i].VendorId ||
			ec_slave[ec_index].eep_id != servo[i].ProductId) {
			servo[i].slave = NULL;
			PRINTF("Servo%d: The configured VendorId and ProductId don't match the actual values in the ESI\r\n");
			PRINTF("\tThe configured VendorId and ProductId: 0x%x:0x%x\r\n", servo[i].VendorId, servo[i].ProductId);
			PRINTF("\tThe actual VendorId and ProductId: 0x%x:0x%x\r\n", i, ec_slave[ec_index].eep_man, ec_slave[ec_index].eep_id);
			return -1;
		}
		servo[i].slave = &ec_slave[ec_index];
	}

	return 0;
}

static struct servo_t* slave2servo(uint16 slave)
{
	int i;
	for (i = 0; i < MAX_SERVO; i++) {
		if (servo[i].slave_index + 1 == slave) {
			return &servo[i];
		}
	}
	return NULL;
}

static int general_servo_setup(uint16 slave)
{
	struct servo_t *svo = slave2servo(slave);
	int8_t mode = op_mode_csp;

	if (svo) {
		if(servo_pdo_remap(svo) < 0) {
			return -1;
		}
	}

	if (ec_SDOwrite(slave, 0x6060, 0, FALSE, sizeof(mode), &mode, EC_TIMEOUTSAFE) < 0) {
		return -1;
	}

	return 0;
}

static int nxp_servo_setup(uint16 slave)
{
	struct servo_t *svo = slave2servo(slave);
	int8_t mode = op_mode_csp;
	if (svo) {
		if(servo_pdo_activate_map(svo) < 0) {
			return -1;
		}
	}

	if (ec_SDOwrite(slave, 0x6060, 0, FALSE, sizeof(mode), &mode, EC_TIMEOUTSAFE) < 0) {
		return -1;
	}

	return 0;
}

static int asda_b3_servo_setup(uint16 slave)
{
	struct servo_t *svo = slave2servo(slave);
	int8_t mode = op_mode_csp;
	int8_t num_8b[2];
	int wkc = 0;

	if (svo) {
		if(servo_pdo_remap(svo) < 0) {
			return -1;
		}
	}

	if (CYCLE_PERIOD_NS > 1000000) { // > 1ms
		num_8b[0] = (int8_t)(CYCLE_PERIOD_NS / 1000000);
		num_8b[1] = -3;
	} else if (CYCLE_PERIOD_NS > 256000) {// > 256us
		num_8b[0] = (int8_t)(CYCLE_PERIOD_NS / 1000);
		num_8b[1] = -6;
	} else if (CYCLE_PERIOD_NS > 256000) { // < 256us
		num_8b[0] = (int8_t)(CYCLE_PERIOD_NS / 10000);
		num_8b[1] = -5;
	}

	wkc += ec_SDOwrite(slave, 0x60c2, 0x01, FALSE, 1, &num_8b[0], EC_TIMEOUTSAFE);
	wkc += ec_SDOwrite(slave, 0x60c2, 0x02, FALSE, 1, &num_8b[1], EC_TIMEOUTSAFE);
	wkc += ec_SDOwrite(slave, 0x6060, 0x00, FALSE, 1, &mode, EC_TIMEOUTSAFE);

	return wkc == 3 ? 0 : -1;
}

static void servo_setup(struct servo_t *servo, int servo_num) {
	int i;
	for (i = 0; i < servo_num; i++) {
		if (servo[i].VendorId == asda_b3_VendorId && servo[i].ProductId == asda_b3_ProductId) {
			servo[i].slave->PO2SOconfig = asda_b3_servo_setup;
		} else if (servo[i].VendorId == nxp_VendorId && servo[i].ProductId == nxp_ProductId) {
			servo[i].slave->PO2SOconfig = nxp_servo_setup;
		} else {
			servo[i].slave->PO2SOconfig = general_servo_setup;
		}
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

void control_task(void *arg)
{
	int expectedWKC;
	volatile int wkc;
	int i;
	bool all_axis_enabled = true;
	bool all_slave_OP = true;
	const TickType_t xBlockTime = pdMS_TO_TICKS(100);
	PRINTF("Starting motion task\r\n");

	/* initialise SOEM, and if_port */
#ifdef SOEM_SECONDARY_PORT
	if (! ec_init_redundant(SOEM_PRIMARY_PORT_NAME, SOEM_SECONDARY_PORT_NAME)) {
		PRINTF("ec_init_redundent failed on primary port: %s secondary port: %s succeeded.\r\n"
			   ,SOEM_PRIMARY_PORT_NAME, SOEM_SECONDARY_PORT_NAME);
		return;
	} else {
		PRINTF("ec_init_redundent succeeded on primary port: %s secondary port: %s succeeded.\r\n" 
			   ,SOEM_PRIMARY_PORT_NAME, SOEM_SECONDARY_PORT_NAME);
	}
#else
	if (!ec_init(SOEM_PRIMARY_PORT_NAME)) {
		PRINTF("ec_init failed on %s .\r\n",SOEM_PRIMARY_PORT_NAME);
		return;
	}else {
		PRINTF("ec_init succeeded on %s .\r\n",SOEM_PRIMARY_PORT_NAME);
	}
#endif

	/* find and auto-config slaves */
	if (ec_config_init(FALSE) > 0 ) {
		PRINTF("%d slaves found and configured.\r\n",ec_slavecount);
		if (ec_slavecount < MAX_SERVO) {
			PRINTF("The number of scanned servo does not match the configed value.\r\n");
			return;
		}

		if (servo_config_init(servo, axis) < 0) {
			PRINTF("The servo config failed.\r\n");
			return;
		}

		ec_configdc();

		for (i = 0; i < MAX_SERVO; i++) {
			if(servo[i].slave->hasdc > 0) {
			ec_dcsync0(servo[i].slave_index + 1, TRUE, CYCLE_PERIOD_NS, CYCLE_PERIOD_NS * 3);
			}
		}

		servo_setup(servo, MAX_SERVO);
		ec_config_map(&IOmap);

		for (i = 0; i < MAX_AXIS; i++) {
			axis_nc_init(&axis[i], tp[i], CYCLE_PERIOD_NS);
		}

		/* wait for all slaves to reach SAFE_OP state */
		PRINTF("Wait for all slaves to reach SAFE_OP state.\r\n");
		if (ec_statecheck(0, EC_STATE_SAFE_OP,  EC_TIMEOUTSTATE * 4) != EC_STATE_SAFE_OP) {
			ec_readstate();
			for (int i = 1; i <= ec_slavecount; i++) {
				if ((ec_slave[i].state & 0xF) != EC_STATE_SAFE_OP) {
					printf("Slave %d state=0x%02x\r\n", i, ec_slave[i].state);
				}
			}
			return;
		}

		PRINTF("\tAll slaves reach SAFE_OP state.\r\n");
		for (i = 0; i < MAX_AXIS; i++) {
			PDO_write_targe_position(&axis[i], axis[i].current_position);
			axis_nc_start(&axis[i]);
		}

		PRINTF("segments : %d : %lu %lu %lu %lu\r\n",ec_group[0].nsegments ,ec_group[0].IOsegment[0],ec_group[0].IOsegment[1],ec_group[0].IOsegment[2],ec_group[0].IOsegment[3]);
		PRINTF("Request operational state for all slaves\r\n");
		expectedWKC = (ec_group[0].outputsWKC * 2) + ec_group[0].inputsWKC;
		PRINTF("Calculated workcounter %d\r\n", expectedWKC);

		/* send one valid process data to make outputs in slaves happy*/
		ec_send_processdata();
		ec_receive_processdata(EC_TIMEOUTRET);

		/* request OP state for all slaves */
		ec_slave[0].state = EC_STATE_OPERATIONAL;
		ec_writestate(0);

		/* send one valid process data to make outputs in slaves happy*/
		ec_send_processdata();

		all_slave_OP = false;
		all_axis_enabled = false;
		Running = true;
		while (Running) {
			/* SOEM receive data */
			wkc = ec_receive_processdata(EC_TIMEOUTRET);

			/* Wait for all axes enabled. */
			if (all_slave_OP == true && all_axis_enabled == false) {
				for(i = 0; i < MAX_AXIS; i++) {
					if (cia402_enable_axis(&axis[i]) == false) {
						all_axis_enabled = false;
						break;
					}
				}

				if (i == MAX_AXIS) {
					all_axis_enabled = true;
				}
			}

			if(wkc >= expectedWKC) {
				if (all_axis_enabled == true && all_slave_OP == true) {
				/* servo motor application processing code */
					for(i = 0; i < MAX_AXIS; i++) {
						axis[i].current_velocity = PDO_read_actual_velocity(&axis[i]);
						axis[i].current_position = PDO_read_actual_position(&axis[i]);
						if (axis[i].axis_status.csp_status == csp_status_running || axis[i].axis_status.csp_status == csp_status_pre_stop) {
							int pos = axis_nc_get_next_pos(&axis[i]);
							PDO_write_targe_position(&axis[i], pos);
						}
					}
				}
			} else {
				all_axis_enabled = false;
				all_slave_OP = false;
			}

			/* Check all slaves reach OP mode.*/
			if (all_slave_OP == false) {
				if (ec_statecheck(0, EC_STATE_OPERATIONAL, 1000) == EC_STATE_OPERATIONAL) {
					all_slave_OP = true;
				} else {
					// ec_readstate();
					// for (i = 1; i <= ec_slavecount; i++) {
					// 	if (ec_slave[i].state != EC_STATE_OPERATIONAL) {
					// 		if (ec_slave[i].state == (EC_STATE_SAFE_OP + EC_STATE_ERROR)) {
					// 			ec_slave[i].state = (EC_STATE_SAFE_OP + EC_STATE_ACK);
					// 			ec_writestate(i);
					// 		} else if (ec_slave[i].state == EC_STATE_SAFE_OP) {
					// 			ec_slave[i].state = EC_STATE_OPERATIONAL;
					// 			ec_writestate(i);
					// 		} else if (ec_slave[i].state > EC_STATE_NONE) {
					// 			if (ec_reconfig_slave(i, EC_TIMEOUTMON)) {
					// 				ec_slave[i].islost = FALSE;
					// 			}
					// 		} else if (!ec_slave[i].islost) {
					// 			/* re-check state */
					// 			ec_statecheck(i, EC_STATE_OPERATIONAL, EC_TIMEOUTRET);
					// 			if (ec_slave[i].state == EC_STATE_NONE) {
					// 				ec_slave[i].islost = TRUE;
					// 			}
					// 		}

					// 		if (ec_slave[i].islost) {
					// 			if(ec_slave[i].state == EC_STATE_NONE) {
					// 				if (ec_recover_slave(i, EC_TIMEOUTMON)) {
					// 					ec_slave[i].islost = FALSE;
					// 				}
					// 			} else {
					// 				ec_slave[i].islost = FALSE;
					// 			}
					// 		}
					// 	}
					// }
				}
			}

			/* SOEM transmit data */
			ec_send_processdata();
			ulTaskNotifyTake(pdFALSE, xBlockTime);
		}
	} else {
		/* stop SOEM, close ports */
		ec_close();
		PRINTF("ec_config failed.\r\n");
	}

	return;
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

    rt_task = xTaskCreateStatic(/* The function that implements the task. */
                                control_task, "RT_task", RT_TASK_STACK_SIZE,  NULL, configMAX_PRIORITIES - 1,
                                rt_task_stack, &xTaskBuffer);

    vTaskStartScheduler();
    return 0;
}

