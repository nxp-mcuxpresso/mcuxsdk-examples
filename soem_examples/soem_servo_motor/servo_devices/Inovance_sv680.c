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
#include "err_def.h"

int sv680_PO2SOconfig(uint16 slave)
{
    int8_t mode;
    int ret = 0;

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
        PRINTF(" Slave: %d pdo_mapping failed (ret = %d) \r\n", slave, ret);
        return ret;
    }

    /* Mailbox->CoE->InitCmd */
    mode = 8;
    if ((ret = ec_SDOwrite(slave, 0x6060, 0, FALSE, sizeof(mode), &mode, EC_TIMEOUTSAFE)) < 0)
    {
        PRINTF(" Slave: %d Init CMD failed (ret = %d) \r\n", slave, ret);
        return -ERR_CIA402_MODE_WRITE_FAILED;
    }
    return 0;
}
