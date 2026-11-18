/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __ASDA_B3___H_
#define __ASDA_B3___H_

#define asda_b3_VendorId   0x000116c7
#define asda_b3_ProductId  0x003E0402
#define asda_b3_resolution 0x1FFFF // 2^17bits Pulses per motor revolution
#define asda_b3_alex_num   0x1     // the number of motor in this EtherCAT servo.

int hcha_x3e_PO2SOconfig(uint16 slave);
#endif