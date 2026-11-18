/*
 * Copyright 2024-2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include <math.h>
#include "axis_nc.h"
#include "cia402.h"
#include "ethercat.h"
#include "servo.h"
#include "err_def.h"

void axis_nc_init(struct axis_t *axis, uint32_t vmax, uint32_t accel, uint32_t decel, uint32_t ratio)
{
    struct axis_nc_t *axis_nc = &axis->axis_nc;
    uint32_t resolution       = axis->servo->resolutions[axis->axis_offset];
    axis_nc->axis             = axis;
    axis_nc->tp_producer      = 0;
    axis_nc->tp_consumer      = 0;
    axis_nc->vmax             = vmax;
    axis_nc->accel            = accel;
    axis_nc->decel            = decel;
    axis_nc->scale            = resolution / ratio;
    axis_nc->current_pos      = axis->current_position / axis_nc->scale;
    axis_nc->period_ns        = axis->servo->period;
}

int32_t axis_nc_set_point(struct axis_nc_t *axis_nc)
{
    int32_t pos = axis_nc->axis->current_position;
    uint32_t tpIndex;
    if (isTrajPlannerEmpry(axis_nc))
    { // traj planner is empty
        return pos;
    }

    tpIndex = axis_nc->tp_consumer;
    pos     = (int32_t)(axis_nc->tp_set_point(axis_nc, tpIndex) * axis_nc->scale);
    if (axis_nc->tp_isDone(axis_nc, tpIndex))
    {
        TrajPlannerPop(axis_nc);
    }
    return pos;
}

int axis_nc_MoveToPositionInTime(struct axis_nc_t *axis_nc, int32_t target_pos, uint32_t requestTime_ms)
{
    uint32_t tpIndex = axis_nc->tp_producer;
    int ret          = 0;
    if (isTrajPlannerFull(axis_nc))
    { // traj planner is full
        return -ERR_TRAJ_FULL;
    }

    ret = axis_nc->tp_update(axis_nc, tpIndex, target_pos, requestTime_ms);
    if (ret < 0)
    {
        return ret;
    }
    TrajPlannerPush(axis_nc);
    return ret;
}