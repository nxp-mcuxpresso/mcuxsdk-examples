/*
 * Copyright 2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <string.h>
#include <stdio.h>
#include <inttypes.h>
#include <math.h>
#include <stdlib.h>
#include "axis_nc.h"
#include "servo.h"

int servo_synced_check(struct servo_t *servo, int servo_num, int32_t threshold_ns)
{
	int ret = 0;
	int i;
	int wkc;
	int32_t diff;
	for (i = 0; i < servo_num; i++) {
		if (!servo[i].synced) {
			wkc = ecx_FPRD(ecx_context.port, servo[i].slave->configadr, ECT_REG_DCSYSDIFF, sizeof(diff), &diff, EC_TIMEOUTRET);
			if (wkc == 1 && abs(diff) < threshold_ns) {
				servo[i].synced = 1;
			} else {
				ret = -1;
				break;
			}
		}
	}
	return ret;
}