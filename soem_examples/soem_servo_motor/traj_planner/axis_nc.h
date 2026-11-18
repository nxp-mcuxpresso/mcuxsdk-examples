/*
 * Copyright 2024-2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __AXIS__NC____H__
#define __AXIS__NC____H__
#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include <stdbool.h>

struct axis_nc_t
{
    uint32_t vmax;  /* max velocity, Units per second */
    uint32_t accel; /* acceleration, Units per second2 */
    uint32_t decel; /* deceleration, Units per second2 */
    int32_t scale;  /* encoder counts per unit */
    int32_t current_pos;
    uint32_t op_time_ms;
    uint32_t period_ns;

    uint32_t tp_producer;
    uint32_t tp_consumer;
    uint32_t tp_num;
    void *tp;
    double (*tp_set_point)(struct axis_nc_t *axis_nc, uint32_t tpIndex);
    int (*tp_update)(struct axis_nc_t *axis_nc, uint32_t tpIndex, int32_t target_pos, uint32_t requestTime_ms);
    bool (*tp_isDone)(struct axis_nc_t *axis_nc, uint32_t tpIndex);
    struct axis_t *axis;
};

static inline bool isTrajPlannerEmpry(struct axis_nc_t *axis_nc)
{
    return ((axis_nc)->tp_producer) == ((axis_nc)->tp_consumer) ? true : false;
}

static inline bool isTrajPlannerFull(struct axis_nc_t *axis_nc)
{
    uint32_t index = axis_nc->tp_producer + 1;

    if (index >= axis_nc->tp_num)
        index = 0;

    return index == axis_nc->tp_consumer ? true : false;
}

static inline void TrajPlannerPush(struct axis_nc_t *axis_nc)
{
    axis_nc->tp_producer++;
    if (axis_nc->tp_producer >= axis_nc->tp_num)
        axis_nc->tp_producer = 0;
}

static inline uint32_t TrajPlannerPop(struct axis_nc_t *axis_nc)
{
    axis_nc->tp_consumer++;
    if (axis_nc->tp_consumer >= axis_nc->tp_num)
    {
        axis_nc->tp_consumer = 0;
    }

    return axis_nc->tp_consumer;
}

void axis_nc_init(struct axis_t *axis, uint32_t vmax, uint32_t accel, uint32_t decel, uint32_t ratio);
int32_t axis_nc_set_point(struct axis_nc_t *axis_nc);
int axis_nc_MoveToPositionInTime(struct axis_nc_t *axis_nc, int32_t target_pos, uint32_t requestTime_ms);

#endif
