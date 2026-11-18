/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdio.h>
#include <string.h>
#include <inttypes.h>

#include "ethercat.h"
#include "servo.h"
#include "cia402.h"
#include "axis_nc.h"
#include "err_def.h"

int asda_b3_PO2SOconfig(uint16 slave)
{
    int ret               = 0;
    struct servo_t *servo = slave2servo(slave);
    int8_t value_u8[2];
    /*
     * In the ESI XML file, an RxRdo or TxPdo element with the attribute Fixed == "false"
     * indicates that the PDO assignment is configurable.
     *
     * <RxPdo Fixed="false" Sm="2">
     *      <Index>#x1600</Index>
     * <TxPdo Fixed="false" Sm="3">
     *      <Index>#x1a00</Index>
     * Call "general_pdo_mapping" function to remap a minimal PDO assignment.
     */
    ret = general_pdo_mapping(slave, 0x1A00, 0x1600);

    if (ret < 0)
    {
        return ret;
    }

    /* Mailbox->CoE->InitCmd */
    value_u8[0] = 8;
    if (ec_SDOwrite(slave, 0x6060, 0, FALSE, sizeof(uint8_t), &value_u8[0], EC_TIMEOUTSAFE) < 0)
    {
        return -ERR_CIA402_MODE_WRITE_FAILED;
    }

    if (servo->period > 1000000)
    { // > 1ms
        value_u8[0] = (int8_t)(servo->period / 1000000);
        value_u8[1] = -3;
    }
    else if (servo->period > 256000)
    { // > 256us
        value_u8[0] = (int8_t)(servo->period / 1000);
        value_u8[1] = -6;
    }
    else if (servo->period > 256000)
    { // < 256us
        value_u8[0] = (int8_t)(servo->period / 10000);
        value_u8[1] = -5;
    }
    if (ec_SDOwrite(slave, 0x60c2, 0x01, FALSE, 1, &value_u8[0], EC_TIMEOUTSAFE) < 0)
    {
        return -ERR_CIA402_SDO_WRITE_FAILED;
    }

    if (ec_SDOwrite(slave, 0x60c2, 0x02, FALSE, 1, &value_u8[1], EC_TIMEOUTSAFE) < 0)
    {
        return -ERR_CIA402_SDO_WRITE_FAILED;
    }

    return 0;
}
