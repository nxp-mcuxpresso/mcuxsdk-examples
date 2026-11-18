/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdio.h>
#include <string.h>
#include <inttypes.h>

#include "ethercat.h"
#include "axis_nc.h"
#include "servo.h"
#include "cia402.h"

int nxp_servo_PO2SOconfig(uint16 slave)
{
    struct servo_t *servo = slave2servo(slave);
    int8_t mode;
    uint16_t entryNum;

    uint16_t txPdoAssign[] = {0x1A00};
    uint16_t rxPdoAssign[] = {0x1600};

    if (!servo)
    {
        return -1;
    }

    /*
     * The NXP servos donot support dynamical PDO mapping.
     * Activate the default PDO assignment directly.
     */

    servo_disable_txpdo_assign(servo);
    entryNum = sizeof(txPdoAssign) / sizeof(uint16_t);
    if (servo_active_txpdo_assign(servo, &txPdoAssign[0], entryNum) < 0)
    {
        return -1;
    }

    servo_disable_rxpdo_assign(servo);
    entryNum = sizeof(rxPdoAssign) / sizeof(uint16_t);
    if (servo_active_rxpdo_assign(servo, &rxPdoAssign[0], entryNum) < 0)
    {
        return -1;
    }

    mode = 8;
    if (ec_SDOwrite(slave, 0x6060, 0, FALSE, sizeof(mode), &mode, EC_TIMEOUTSAFE) < 0)
    {
        return -1;
    }
    return 0;
}