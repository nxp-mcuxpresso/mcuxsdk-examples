/*
 * Copyright 2024-2026 NXP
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

static cia402_state_t cia402_axis_state(uint16_t statusword)
{
    switch (statusword & 0x006F)
    {
        case 0x0000:
            return CIA402_NOT_READY_TO_SWITCH_ON;
        case 0x0040:
            return CIA402_SWITCH_ON_DISABLED;
        case 0x0021:
            return CIA402_READY_TO_SWITCH_ON;
        case 0x0023:
            return CIA402_SWITCHED_ON;
        case 0x0027:
            return CIA402_OPERATION_ENABLED;
        case 0x0007:
            return CIA402_QUICK_STOP_ACTIVE;
        case 0x000F:
            return CIA402_FAULT_REACTION_ACTIVE;
        case 0x0008:
            return CIA402_FAULT;
        default:
            return CIA402_UNKNOWN;
    }
}

bool cia402_axis_enable(struct axis_t *axis)
{
    bool ret          = false;
    uint16 statusword = PDO_read_status_word(axis);
    switch (cia402_axis_state(statusword))
    {
        case CIA402_FAULT:
            PDO_write_control_word(axis, contrlword_fault_reset(0));
            break;
        case CIA402_NOT_READY_TO_SWITCH_ON:
        case CIA402_SWITCH_ON_DISABLED:
            PDO_write_control_word(axis, contrlword_shutdown(0));
            break;
        case (CIA402_READY_TO_SWITCH_ON):
            PDO_write_control_word(axis, contrlword_switch_on(0));
            break;
        case CIA402_SWITCHED_ON:
            PDO_write_control_word(axis, contrlword_enable_operation(0));
            break;
        case (CIA402_OPERATION_ENABLED):
            ret = true;
            break;
        default:
            break;
    }
    return ret;
}

int general_pdo_mapping(uint16_t slave, uint16_t txPdoAssignIdx, uint16_t rxPdoAssignIdx)
{
    struct servo_t *servo = slave2servo(slave);
    uint16_t entryNum;
    struct objectEntry_t rxMappingEntrys[] = {
        {.index = 0x6040, .subIndex = 0x00, .bitLen = 0x10}, // controlword
        {.index = 0x607A, .subIndex = 0x00, .bitLen = 0x20}, // Target position
        {.index = 0x60FF, .subIndex = 0x00, .bitLen = 0x20}, // Target velocity
        {.index = 0x6060, .subIndex = 0x00, .bitLen = 0x08}  // op_mode
    };

    struct objectEntry_t txMappingEntrys[] = {
        {.index = 0x6041, .subIndex = 0x00, .bitLen = 0x10}, // statusword
        {.index = 0x6064, .subIndex = 0x00, .bitLen = 0x20}, // actual position
        {.index = 0x606C, .subIndex = 0x00, .bitLen = 0x20}, // actual velocity
        {.index = 0x6061, .subIndex = 0x00, .bitLen = 0x08}  // op_mode display
    };

    struct pdoMapping_t txPdoMappings[] = {{
        .index = txPdoAssignIdx,
        .obNum = sizeof(txMappingEntrys) / sizeof(struct objectEntry_t),
        .entry = &txMappingEntrys[0],
    }};

    struct pdoMapping_t rxPdoMappings[] = {{.index = rxPdoAssignIdx,
                                            .obNum = sizeof(rxMappingEntrys) / sizeof(struct objectEntry_t),
                                            .entry = &rxMappingEntrys[0]}};

    uint16_t txPdoAssign[] = {txPdoAssignIdx};
    uint16_t rxPdoAssign[] = {rxPdoAssignIdx};

    if (!servo)
    {
        return -ERR_SERVO_UNFINDABLE;
    }

    servo_disable_txpdo_assign(servo);
    servo_disable_rxpdo_assign(servo);

    entryNum = sizeof(txPdoMappings) / sizeof(struct pdoMapping_t);
    if (servo_pdo_mapping(servo, &txPdoMappings[0], entryNum) < 0)
    {
        return -9;
    }

    entryNum = sizeof(rxPdoMappings) / sizeof(struct pdoMapping_t);
    if (servo_pdo_mapping(servo, &rxPdoMappings[0], entryNum) < 0)
    {
        return -ERR_CIA402_PDO_MAPPING_FAILED;
    }

    entryNum = sizeof(txPdoAssign) / sizeof(uint16_t);
    if (servo_active_txpdo_assign(servo, &txPdoAssign[0], entryNum) < 0)
    {
        return -ERR_CIA402_PDO_ACTIVATE_FAILED;
    }

    entryNum = sizeof(rxPdoAssign) / sizeof(uint16_t);
    if (servo_active_rxpdo_assign(servo, &rxPdoAssign[0], entryNum) < 0)
    {
        return -ERR_CIA402_PDO_ACTIVATE_FAILED;
    }

    return 0;
}

bool cia402_axis_init(struct axis_t *axis)
{
    struct servo_t *servo = axis->servo;
    int axis_offset       = axis->axis_offset;
    int slave             = servo->slave_index + 1;
    ec_slavet *ec_slave   = axis->servo->slave;
    int wkc, rdl;
    uint16_t rdat;
    uint16 idxloop, nidx, idx, subidxloop, subidx, index;
    uint8 subcnt;
    int32 rdat2;
    uint32 bitOffset = 0;

    axis->controlword     = NULL;
    axis->targe_position  = NULL;
    axis->targe_velocity  = NULL;
    axis->op_mode         = NULL;
    axis->statusword      = NULL;
    axis->actual_position = NULL;
    axis->actual_velocity = NULL;
    axis->op_mode_display = NULL;

    rdl = sizeof(axis->current_position);
    if (ec_SDOread(slave, 0x6064 + axis->axis_offset * 0x800, 0, FALSE, &rdl, &axis->current_position, EC_TIMEOUTRXM) <
        0)
    {
        return false;
    }

    /* detect RxPDOs */
    rdl  = sizeof(rdat);
    rdat = 0;
    wkc  = ec_SDOread(slave, 0x1c12, 0x00, FALSE, &rdl, &rdat, EC_TIMEOUTRXM); // number of 0x1c12
    nidx = rdat;
    if ((wkc > 0) && (rdat > 0))
    {
        /* Loop all PDO's */
        for (idxloop = 1; idxloop <= nidx; idxloop++)
        {
            rdl  = sizeof(rdat);
            rdat = 0;
            /* read PDO assign */
            if (ec_SDOread(slave, 0x1c12, (uint8)idxloop, FALSE, &rdl, &rdat, EC_TIMEOUTRXM) < 0)
            {
                return false;
            }
            /* result is index of PDO */
            idx = etohs(rdat);
            if (idx > 0)
            {
                rdl    = sizeof(subcnt);
                subcnt = 0;
                /* read number of subindexes of PDO */
                if (ec_SDOread(slave, idx, 0x00, FALSE, &rdl, &subcnt, EC_TIMEOUTRXM) < 0)
                {
                    return false;
                }
                subidx = subcnt;
                /* for each subindex */
                for (subidxloop = 1; subidxloop <= subidx; subidxloop++)
                {
                    rdl   = sizeof(rdat2);
                    rdat2 = 0;
                    /* read SDO that is mapped in PDO */
                    if (ec_SDOread(slave, idx, (uint8)subidxloop, FALSE, &rdl, &rdat2, EC_TIMEOUTRXM) < 0)
                    {
                        return false;
                    }
                    rdat2 = etohl(rdat2);
                    index = (rdat2 >> 16) - 0x800 * axis_offset;
                    switch (index)
                    {
                        case 0x6040:
                            axis->controlword = (uint16_t *)(ec_slave->outputs + bitOffset / 8);
                            break;
                        case 0x607A:
                            axis->targe_position = (uint32_t *)(ec_slave->outputs + bitOffset / 8);
                            break;
                        case 0x60FF:
                            axis->targe_velocity = (uint32_t *)(ec_slave->outputs + bitOffset / 8);
                            break;
                        case 0x6060:
                            axis->op_mode = (uint8_t *)(ec_slave->outputs + bitOffset / 8);
                            break;
                        default:
                            break;
                    }
                    /* extract index of SDO */
                    bitOffset += LO_BYTE(rdat2);
                }
            }
        }
    }
    /* detect txPDOs */
    rdl       = sizeof(rdat);
    rdat      = 0;
    bitOffset = 0;
    wkc       = ec_SDOread(slave, 0x1c13, 0x00, FALSE, &rdl, &rdat, EC_TIMEOUTRXM); // number of 0x1c12
    nidx      = rdat;
    if ((wkc > 0) && (rdat > 0))
    {
        /* Loop all PDO's */
        for (idxloop = 1; idxloop <= nidx; idxloop++)
        {
            rdl  = sizeof(rdat);
            rdat = 0;
            /* read PDO assign */
            if (ec_SDOread(slave, 0x1c13, (uint8)idxloop, FALSE, &rdl, &rdat, EC_TIMEOUTRXM) < 0)
            {
                return false;
            }
            /* result is index of PDO */
            idx = etohs(rdat);
            if (idx > 0)
            {
                rdl    = sizeof(subcnt);
                subcnt = 0;
                /* read number of subindexes of PDO */
                if (ec_SDOread(slave, idx, 0x00, FALSE, &rdl, &subcnt, EC_TIMEOUTRXM) < 0)
                {
                    return false;
                }
                subidx = subcnt;
                /* for each subindex */
                for (subidxloop = 1; subidxloop <= subidx; subidxloop++)
                {
                    rdl   = sizeof(rdat2);
                    rdat2 = 0;
                    /* read SDO that is mapped in PDO */
                    if (ec_SDOread(slave, idx, (uint8)subidxloop, FALSE, &rdl, &rdat2, EC_TIMEOUTRXM) < 0)
                    {
                        PRINTF("read idx \r\n", idx);
                        return false;
                    }
                    rdat2 = etohl(rdat2);

                    index = (rdat2 >> 16) - 0x800 * axis_offset;
                    switch (index)
                    {
                        case 0x6041:
                            axis->statusword = (uint16_t *)(ec_slave->inputs + bitOffset / 8);
                            break;
                        case 0x6064:
                            axis->actual_position = (uint32_t *)(ec_slave->inputs + bitOffset / 8);
                            break;
                        case 0x606C:
                            axis->actual_velocity = (uint32_t *)(ec_slave->inputs + bitOffset / 8);
                            break;
                        case 0x6061:
                            axis->op_mode_display = (uint8_t *)(ec_slave->inputs + bitOffset / 8);
                            break;
                        default:
                            break;
                    }
                    /* extract index of SDO */
                    bitOffset += LO_BYTE(rdat2);
                }
            }
        }
    }

    assert(axis->statusword != NULL);
    assert(axis->controlword != NULL);
    assert(axis->targe_position != NULL);
    *axis->targe_position = axis->current_position;
    if (axis->op_mode != NULL)
    {
        *axis->op_mode = 8; // CSP mode
    }
    return true;
}
