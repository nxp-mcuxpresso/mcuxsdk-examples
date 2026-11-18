/*
 * Copyright 2024-2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __SERVO____H__
#define __SERVO____H__
#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include "ethercat.h"
#include "cia402.h"

#ifndef MAX_AXIS_PER_SERVO
#define MAX_AXIS_PER_SERVO 2
#endif

extern struct servo_t *servo_list;
extern struct axis_t *axis_list;

struct objectEntry_t
{
    uint16_t index;
    uint8_t subIndex;
    uint8_t bitLen;
};

struct pdoMapping_t
{
    uint16_t index;
    uint8_t obNum;
    struct objectEntry_t *entry;
};

struct servo_t
{
    uint32 VendorId;
    uint32 ProductId;
    uint32_t period;
    int slave_index; // the position EtherCAT slave in the network.
    ec_slavet *slave;
    int (*PO2SOconfig)(uint16 slave);
    uint32_t resolutions[MAX_AXIS_PER_SERVO];
    int axes_num; // the number of motor in this EtherCAT servo.
};

uint32_t axesNumber();
uint32_t servoNumber();

#define servo_disable_rxpdo_assign(servo) servo_disable_SM_assignment(servo, 0x1C12)
#define servo_disable_txpdo_assign(servo) servo_disable_SM_assignment(servo, 0x1C13)
#define servo_active_rxpdo_assign(servo, pdoAssignEntry, num) \
    servo_active_SM_assignment(servo, 0x1C12, pdoAssignEntry, num)
#define servo_active_txpdo_assign(servo, pdoAssignEntry, num) \
    servo_active_SM_assignment(servo, 0x1C13, pdoAssignEntry, num)

struct servo_t *slave2servo(uint16 slave);
int servo_disable_SM_assignment(struct servo_t *servo, uint16_t pdoAssign);
int servo_active_SM_assignment(struct servo_t *servo, uint16_t pdoAssign, uint16_t *pdoAssignEntry, uint16 num);
int servo_pdo_mapping(struct servo_t *servo, struct pdoMapping_t *pdoMaps, uint16_t num);
int servo_init(struct servo_t *servo, int num);

#endif
