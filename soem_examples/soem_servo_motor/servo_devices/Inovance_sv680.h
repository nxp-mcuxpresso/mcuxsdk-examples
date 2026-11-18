/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __INOVANCE_SV680___H_
#define __INOVANCE_SV680___H_

#define sv680_VendorId   0x00100000
#define sv680_ProductId  0x000c0116
#define sv680_resolution 0x3FFFFFF // 2^26bits Pulses per motor revolution
#define sv680_alex_num   0x1       // the number of motor in this EtherCAT servo.

int sv680_PO2SOconfig(uint16 slave);
#endif