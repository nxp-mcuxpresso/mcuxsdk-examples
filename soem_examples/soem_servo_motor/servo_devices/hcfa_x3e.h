/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __HCFA_X3E___H_
#define __HCFA_X3E___H_

#define hcfa_x3e_VendorId   0x000116c7
#define hcfa_x3e_ProductId  0x003E0402
#define hcfa_x3e_resolution 0x1FFFF // 2^17bits Pulses per motor revolution
#define hcfa_x3e_alex_num   0x1     // the number of motor in this EtherCAT servo.

int hcha_x3e_PO2SOconfig(uint16 slave);
#endif