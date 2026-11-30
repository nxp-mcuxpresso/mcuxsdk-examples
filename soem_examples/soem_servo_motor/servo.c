/*
 * Copyright 2024-2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <string.h>
#include <stdio.h>
#include <inttypes.h>
#include <math.h>
#include <stdlib.h>
#include "cia402.h"
#include "servo.h"
#include "err_def.h"

struct servo_t *servo_list;
uint32_t servo_num = 0;
struct axis_t *axis_list;
uint32_t axes_num = 0;

int servo_pdo_mapping(struct servo_t *servo, struct pdoMapping_t *pdoMaps, uint16_t num)
{
    int slave = servo->slave_index + 1;
    int wkc = 0, wkc_expected = 0;
    uint32_t ob_u32;
    struct pdoMapping_t *pdoMap;
    struct objectEntry_t *ob_entry;
    int i, j;
    uint8_t num_8b = 0;

    for (i = 0; i < num; i++)
    {
        pdoMap = &pdoMaps[i];
        wkc += ec_SDOwrite(slave, pdoMap->index, 0x00, 0, sizeof(num_8b), &num_8b, EC_TIMEOUTSAFE);
        wkc_expected += 1;
        for (j = 0; j < pdoMap->obNum; j++)
        {
            ob_entry = &pdoMap->entry[j];
            ob_u32   = (ob_entry->index << 16) + (ob_entry->subIndex << 8) + ob_entry->bitLen;
            wkc += ec_SDOwrite(slave, pdoMap->index, j + 0x01, 0, sizeof(ob_u32), &ob_u32, EC_TIMEOUTSAFE);
            wkc_expected += 1;
        }
        num_8b = pdoMap->obNum;
        wkc += ec_SDOwrite(slave, pdoMap->index, 0x00, 0, sizeof(num_8b), &num_8b, EC_TIMEOUTSAFE);
        wkc_expected += 1;
    }

    return wkc >= wkc_expected ? 0 : -1;
}

uint32_t axesNumber()
{
    return axes_num;
}

uint32_t servoNumber()
{
    return servo_num;
}

int servo_disable_SM_assignment(struct servo_t *servo, uint16_t pdoAssign)
{
    int slave = servo->slave_index + 1;
    int wkc = 0, wkc_expected = 0;
    uint16 num_16b = 0;
    wkc += ec_SDOwrite(slave, pdoAssign, 0x00, 0, sizeof(num_16b), &num_16b, EC_TIMEOUTSAFE);
    wkc_expected++;
    return wkc >= wkc_expected ? 0 : -1;
}

int servo_active_SM_assignment(struct servo_t *servo, uint16_t pdoAssign, uint16_t *pdoAssignEntry, uint16 num)
{
    int slave = servo->slave_index + 1;
    int wkc = 0, wkc_expected = 0;
    int i;
    uint16 num_16b = 0;

    for (i = 0; i < num; i++)
    {
        wkc += ec_SDOwrite(slave, pdoAssign, 0x01 + i, 0, sizeof(uint16_t), &pdoAssignEntry[i], EC_TIMEOUTSAFE);
        wkc_expected++;
    }
    num_16b = num;
    wkc += ec_SDOwrite(slave, pdoAssign, 0x00, 0, sizeof(num_16b), &num_16b, EC_TIMEOUTSAFE);
    wkc_expected++;
    return wkc >= wkc_expected ? 0 : -1;
}

struct servo_t *slave2servo(uint16 slave)
{
    int i;
    for (i = 0; i < servo_num; i++)
    {
        if (servo_list[i].slave_index + 1 == slave)
        {
            return &servo_list[i];
        }
    }
    return NULL;
}

int servo_init(struct servo_t *servo, int num)
{
    int i, j, z = 0;
    int ec_index = 0;

    for (i = 0; i < num; i++)
    {
        if (servo[i].slave_index >= ec_slavecount)
        {
            PRINTF("Invalid salve index for servo %d\r\n", i);
            return -ERR_SERVO_INVALID_SLAVE_INDEX;
        }
        axes_num += servo[i].axes_num;
    }

    axis_list = (struct axis_t *)malloc(sizeof(struct axis_t) * axes_num);
    if (axis_list == NULL)
    {
        return -ERR_NO_MEMORT;
    }

    for (i = 0; i < num; i++)
    {
        for (j = 0; j < servo[i].axes_num; j++)
        {
            axis_list[z].servo       = servo + i;
            axis_list[z].axis_offset = j;
            z++;
        }
    }

    for (i = 0; i < num; i++)
    {
        ec_index = servo[i].slave_index + 1;
        if (ec_slave[ec_index].eep_man != servo[i].VendorId || ec_slave[ec_index].eep_id != servo[i].ProductId)
        {
            servo[i].slave = NULL;
            PRINTF("Servo%d: The configured VendorId and ProductId don't match the actual values in the ESI\r\n");
            PRINTF("\tThe configured VendorId and ProductId: 0x%x:0x%x\r\n", servo[i].VendorId, servo[i].ProductId);
            PRINTF("\tThe actual VendorId and ProductId: 0x%x:0x%x\r\n", i, ec_slave[ec_index].eep_man,
                   ec_slave[ec_index].eep_id);
            return -ERR_SERVO_PRODUCT_VENDOR_ID_UNMACHED;
        }
        servo[i].slave              = &ec_slave[ec_index];
        servo[i].slave->PO2SOconfig = servo[i].PO2SOconfig;
    }

    servo_list = &servo[0];
    servo_num  = num;
    return 0;
}