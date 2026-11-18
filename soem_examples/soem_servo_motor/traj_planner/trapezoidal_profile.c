/*
 * Copyright 2024-2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <inttypes.h>
#include <math.h>
#include "axis_nc.h"
#include "trapezoidal_profile.h"
#include "err_def.h"

static double trape_planner_set_point(struct axis_nc_t *axis_nc, uint32_t tpIndex)
{
    struct trape_planner_t *tp = &((struct trape_planner_t *)axis_nc->tp)[tpIndex];
    double setPos;
    uint32_t point_index = tp->point_curr;
    if (point_index < tp->accel_end)
        setPos = 0.5 * tp->accel * point_index * point_index;
    else if (tp->point_curr > tp->decel_start)
        setPos = tp->decel_pos + 0.5 * tp->decel * pow((point_index - tp->decel_start), 2);
    else
        setPos = tp->accel_pos + tp->peak_vel * (point_index - tp->accel_end);
    if (tp->sign)
        setPos *= -1;
    setPos += tp->origin_pos;
    tp->point_curr++;
    if (tp->point_curr >= tp->points_num)
    {
        tp->done       = true;
        tp->point_curr = 0;
    }
    return setPos;
}

static bool trape_planner_isDone(struct axis_nc_t *axis_nc, uint32_t tpIndex)
{
    struct trape_planner_t *tp = &((struct trape_planner_t *)axis_nc->tp)[tpIndex];
    return tp->done;
}

/* Uising trapezoidal move profile */
static int trape_planner_update(struct axis_nc_t *axis_nc,
                                uint32_t tpIndex,
                                int32_t target_pos,
                                uint32_t requestTime_ms)
{
    struct trape_planner_t *tp = &((struct trape_planner_t *)axis_nc->tp)[tpIndex];
    double delta_pos           = (double)target_pos - axis_nc->current_pos;
    double accel               = tp->accel;
    double decel               = tp->decel;
    double vmax                = tp->vmax;
    uint32_t points_num        = (uint64_t)requestTime_ms * 1000000 / axis_nc->period_ns;
    double a0, b0, c0;
    if (delta_pos < 0)
    {
        tp->sign = 1;
        delta_pos *= -1;
    }
    else
    {
        tp->sign = 0;
    }
    a0 = 0.5 * (accel + accel * accel / decel);
    b0 = -accel * points_num;
    c0 = delta_pos;

    tp->points_num = points_num;
    tp->origin_pos = axis_nc->current_pos;
    tp->point_curr = 0;
    tp->done       = false;

    double delta = b0 * b0 - 4 * a0 * c0;
    if (delta < 0)
    {
        return -ERR_TRAJ_TARGET_UNREACHABLE; // can not receive the target position within the request time
    }
    double t0 = (-1 * b0 - sqrt(delta)) / 2 / a0;
    double t1 = points_num - accel * t0 / decel;
    if (t0 * accel > vmax)
    {
        return -ERR_TRAJ_EXCEED_MAX_VELOCITY; // the peak_vel exceeds the maximum velocity
    }
    tp->accel_pos        = 0.5 * accel * t0 * t0;
    tp->decel_pos        = tp->accel_pos + accel * t0 * (t1 - t0);
    tp->accel_end        = (uint32_t)(t0 + 0.5);
    tp->decel_start      = (uint32_t)(t1 + 0.5);
    tp->peak_vel         = accel * t0;
    axis_nc->current_pos = target_pos;
    return 0;
}

int trape_planner_init(struct axis_nc_t *axis_nc, uint32_t tp_num)
{
    struct trape_planner_t *tp = NULL;
    tp                         = (struct trape_planner_t *)malloc(sizeof(struct trape_planner_t) * tp_num);
    if (tp == NULL)
    {
        return -ERR_NO_MEMORT;
    }
    axis_nc->tp           = tp;
    axis_nc->tp_num       = tp_num;
    axis_nc->tp_set_point = &trape_planner_set_point;
    axis_nc->tp_isDone    = &trape_planner_isDone;
    axis_nc->tp_update    = &trape_planner_update;
    for (int i = 0; i < tp_num; i++)
    {
        tp[i].accel      = axis_nc->accel / (NSEC_PER_SEC / (double)axis_nc->period_ns);
        tp[i].decel      = axis_nc->decel / (NSEC_PER_SEC / (double)axis_nc->period_ns);
        tp[i].vmax       = axis_nc->vmax / (NSEC_PER_SEC / (double)axis_nc->period_ns);
        tp[i].done       = 0;
        tp[i].point_curr = 0;
    }
    return 0;
}