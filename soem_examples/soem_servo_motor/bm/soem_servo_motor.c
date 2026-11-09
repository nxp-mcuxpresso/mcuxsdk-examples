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
#define CONTROL_LOOP_NS 2000000 // 2ms
#define PDO_TIMEOUT 2U // 2US

#define MOVE_TIME_MS 1000   // 1 second
#define AXES_NUM 2
int32_t position_points[][AXES_NUM] = { // Unit is degree
	{270,  270},
	{180,  180},
	{-180,   0},
	{0,    180},
	{45,   -45},
	{45,   -45},
	{270, 180}
};

/*******************************************************************************
 * Variables
 ******************************************************************************/
struct servo_t servo[] = {
	{
		.slave_index = 0,
		.VendorId = sv680_VendorId,
		.period = CONTROL_LOOP_NS,
		.ProductId = sv680_ProductId,
		.PO2SOconfig = sv680_PO2SOconfig,
		.axes_num = sv680_alex_num,
		.resolutions = {sv680_resolution}
	},
	{
		.slave_index = 1,
		.VendorId = hcfa_x3e_VendorId,
		.ProductId = hcfa_x3e_ProductId,
		.period = CONTROL_LOOP_NS,
		.PO2SOconfig = hcha_x3e_PO2SOconfig,
		.axes_num = hcfa_x3e_alex_num,
		.resolutions = {hcfa_x3e_resolution}
	}
};

static char IOmap[200];

bool all_axis_enabled = true;
bool all_slave_OP = true;
bool loop_start = false;
int expectedWKC;

/*******************************************************************************
 * Prototypes
 ******************************************************************************/

/*******************************************************************************
 * Code
 ******************************************************************************/

 int MoveAllAxisToInTime(int32_t *target_pos, int axes_num)
{
	int ret = 0;
	for (int i = 0; i < axes_num; i++) {
		while(isTrajPlannerFull(&axis_list[i].axis_nc));
		if ((ret = axis_nc_MoveToPositionInTime(&axis_list[i].axis_nc , target_pos[i], MOVE_TIME_MS)) < 0) {
			if (ret == -ERR_TRAJ_FULL) {
				PRINTF("Warr axis:%d Traj_planner is full\r\n", i);
				return ret;
			} else if (ret == -ERR_TRAJ_TARGET_UNREACHABLE) {
				PRINTF("ERR: axis:%d Target position %d is unreachable in %dms\r\n", i, target_pos[i], MOVE_TIME_MS);
				return ret;
			} else if (ret == -ERR_TRAJ_EXCEED_MAX_VELOCITY) {
				PRINTF("ERR: axis:%d The peak velocity will exceed the vmax to reach target %d in %dms\r\n", i, target_pos[i], MOVE_TIME_MS);
				return ret;				
			}
		}
	}
	return ret;
}

void MoveAllAxisToZero(int axes_num)
{
	int ret = 0;
	uint32_t move_time = MOVE_TIME_MS;
	int i = 0;
	while (1) {
		if ((ret = axis_nc_MoveToPositionInTime(&axis_list[i].axis_nc , 0, move_time)) < 0) {
			if (ret == -ERR_TRAJ_FULL) {
				PRINTF("Warr axis:%d Traj_planner is full\r\n", i);
			}else if (ret == -ERR_TRAJ_TARGET_UNREACHABLE || ret == -ERR_TRAJ_EXCEED_MAX_VELOCITY) {
				move_time += MOVE_TIME_MS;  // Add movement time.
			}
		} else {
			i++;
			if (i == axes_num) {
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
	if (! ec_init_redundant(SOEM_PRIMARY_PORT_NAME, SOEM_SECONDARY_PORT_NAME)) {
		PRINTF("ec_init_redundent failed on primary port: %s secondary port: %s succeeded.\r\n" \
			   ,SOEM_PRIMARY_PORT_NAME, SOEM_SECONDARY_PORT_NAME);
		return -1;
	} else {
		PRINTF("ec_init_redundent succeeded on primary port: %s secondary port: %s succeeded.\r\n" \
			   ,SOEM_PRIMARY_PORT_NAME, SOEM_SECONDARY_PORT_NAME);
	}
#else
	if (!ec_init(SOEM_PRIMARY_PORT_NAME)) {
		PRINTF("ec_init failed on %s .\r\n",SOEM_PRIMARY_PORT_NAME);
		return -1;
	}else {
		PRINTF("ec_init succeeded on %s .\r\n",SOEM_PRIMARY_PORT_NAME);
	}
#endif
	return 0;
}

int network_port_link_detect(void)
{
	ec_opt *port_opt;
 #ifdef SOEM_SECONDARY_PORT
      port_opt = &ecx_context.port->port_opt[0];
	  if (port_opt->port_link_status(port_opt->port_pri)) {
		return 1;
	  }

      port_opt = &ecx_context.port->port_opt[1];
	  if (port_opt->port_link_status(port_opt->port_pri)) {
		return 1;
	  }
#else
      port_opt = &ecx_context.port->port_opt[0];
	  if (port_opt->port_link_status(port_opt->port_pri)) {
		return 1;
	  }
#endif
	return 0;
}

void wakeup_rt_task(void)
{
	volatile int wkc;
	int i;

	get_system_time(); // Call periodically in case the SysTick counter overflows.  
	if (loop_start) {

		wkc = ec_receive_processdata(PDO_TIMEOUT);

		/* Wait for all axes enabled. */
		if (all_axis_enabled == false) {
			for(i = 0; i < axes_num; i++) {
				if (cia402_axis_enable(&axis_list[i]) == false) {
					all_axis_enabled = false;
					break;
				}
			}

			if (i == axes_num) {
				all_axis_enabled = true;
			}
		}

		if(wkc >= expectedWKC) {
			if (all_axis_enabled == true && all_slave_OP == true) {
				/* servo motor application processing code */
				for(i = 0; i < axes_num; i++) {
					axis_list[i].current_velocity = PDO_read_actual_velocity(&axis_list[i]);
					axis_list[i].current_position = PDO_read_actual_position(&axis_list[i]);
					
					int32_t pos = axis_nc_set_point(&axis_list[i].axis_nc);
					PDO_write_targe_position(&axis_list[i], pos);
				}
			}
		} else {
	//		all_axis_enabled = false;
	//		all_slave_OP = false;
		}

		/* SOEM transmit data */
		ec_send_processdata();
	}
}

/*!
 * @brief Main function
 */
int main(void)
{
	BOARD_InitHardware();
	PRINTF("Start the soem_servo_motor baremetal example...\r\n");

	loop_start = false;
	system_time_init(0, CONTROL_LOOP_NS);
	if_port_init();
	SysTick_Init();

	if (network_port_init() < 0) {
		PRINTF("Network ports initialization failed.\r\n");
		return -1;
	}

	while (!network_port_link_detect()); // Waiting until the link is up on at least one network port
	SDK_DelayAtLeastUs(1000000, SDK_DEVICE_MAXIMUM_CPU_CLOCK_FREQUENCY);

	if (ec_config_init(FALSE) <= 0 ) {
		PRINTF("EtherCAT network scanning failed.\r\n");
		return -1;
	}
	
	PRINTF("%d slaves found and configured.\r\n",ec_slavecount);
	if (ec_slavecount < sizeof(servo)/sizeof(struct servo_t)) {
		PRINTF("The number of scanned servo does not match the configed value.\r\n");
		return -1;
	}

	/*  Called when all slaves are in Init or Pre-op status */
	 if (servo_init(servo, sizeof(servo)/sizeof(struct servo_t)) < 0) {
	 	PRINTF("The servo config failed.\r\n");
	 	return -1;
	 }

	ec_configdc();
	for (int i = 0; i < sizeof(servo)/sizeof(struct servo_t); i++) {
		if(servo[i].slave->hasdc > 0) {
			ec_dcsync0(servo[i].slave_index + 1, TRUE, CONTROL_LOOP_NS, CONTROL_LOOP_NS * 3);
		}
	}

	ec_config_map(&IOmap);

    ec_statecheck(0, EC_STATE_SAFE_OP, EC_TIMEOUTSTATE * 4);
	/* wait for all slaves to reach SAFE_OP state */
	
	if (ec_statecheck(0, EC_STATE_SAFE_OP,  EC_TIMEOUTSTATE * 4) != EC_STATE_SAFE_OP) {
		ec_readstate();
		for (int i = 1; i <= ec_slavecount; i++) {
			if ((ec_slave[i].state & 0xF) != EC_STATE_SAFE_OP) {
				PRINTF("Slave %d state=0x%02x\r\n", i, ec_slave[i].state);
			}
		}
			return -1;
	 }

	 /*  Called after PDO Mapping */
	for (int i = 0; i < axes_num; i++) {
		if (!cia402_axis_init(&axis_list[i])) {
			PRINTF("The CiA402 axie %d initialization failed.\r\n", 1);
			return -1;
		}
	}

	// vmax = 360 * 4,  4 revolutions per sencod.
	// accel = 360,     The increase of the velocity is 1 revolution per sencod.
	// decel = 360,     The decrease of the velocity is 1 revolution per sencod.
	// ratio = 360      Conversion ratio to one revolution to one degree.
	for (int i = 0; i < axes_num; i++) {
		axis_nc_init(&axis_list[i], 360 * 10 , 360*4, 360*4, 360);
	}

	for (int i = 0; i < axes_num; i++) {
		if (trape_planner_init(&axis_list[i].axis_nc, 2) < 0) {
			PRINTF("trape_planner initialization failed.\r\n");
			return -1;
		}
	}

	PRINTF("Request operational state for all slaves\r\n");
	
	expectedWKC = (ec_group[0].outputsWKC * 2) + ec_group[0].inputsWKC;
	PRINTF("Expected WKC %d\r\n", expectedWKC);

	/* request OP state for all slaves */
	ec_slave[0].state = EC_STATE_OPERATIONAL;
	/* send one valid process data to make outputs in slaves happy*/
	ec_send_processdata();
	ec_receive_processdata(PDO_TIMEOUT);
	ec_writestate(0);

    for (int i = 0; i < 2000; i++) {
	    ec_send_processdata();
        ec_receive_processdata(PDO_TIMEOUT);
        ec_statecheck(0, EC_STATE_OPERATIONAL, 5000);
		if (ec_slave[0].state == EC_STATE_OPERATIONAL) {
			break;
		}
	}

    if (ec_slave[0].state != EC_STATE_OPERATIONAL) {
        PRINTF("Cannot enter OP\n");
        return false;
    }

    PRINTF("All slaves in OP\r\n");

	all_slave_OP = true;
	all_axis_enabled = false;
	loop_start = true;

	MoveAllAxisToZero(axes_num);
	while(1) {
		for (int i = 0; i < sizeof(position_points) / axes_num / sizeof(int32_t); i++) {
			PRINTF("%d %d %d\r\n", i, axis_list[0].current_position / (int)axis_list[0].axis_nc.scale, axis_list[1].current_position / (int)axis_list[1].axis_nc.scale);
			if (MoveAllAxisToInTime(&position_points[i][0], axes_num) < 0) {
				return -1;
			}
		}
	}
}