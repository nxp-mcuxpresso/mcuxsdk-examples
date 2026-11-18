/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __NXP_SERVO____H_
#define __NXP_SERVO____H_

#define nxp_servo_VendorId   0x00000CC2
#define nxp_servo_ProductId  0x00000002
#define nxp_servo_resolution 0x1FFFF // 2^17bits Pulses per motor revolution

#define nxp_servo_alex_num 0x1       // the number of motor in this EtherCAT servo.

int nxp_servo_PO2SOconfig(uint16 slave);
#endif