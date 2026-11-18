/*
 * Copyright 2024-2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __TRAPEZOIDAL_PROFILE____H__
#define __TRAPEZOIDAL_PROFILE____H__
#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#ifndef NSEC_PER_SEC
#define NSEC_PER_SEC (1000000000U)
#endif

/*           accel_pos      decel_pos
 *                 |________________|
 *            |   /|  peak_vel      |\   |
 *            |  / |                | \  |
 *            | /                      \ |
 *    ________|/                        \|__________
 *            |                          |
 *        origin_pos                  target_pos
 */
struct trape_planner_t
{
    uint32_t points_num; // the number of interpolation value
    double accel;
    double decel;
    double vmax;
    double peak_vel;
    uint32_t point_curr;
    double origin_pos;
    double accel_pos;
    double decel_pos;
    uint32_t accel_end;
    uint32_t decel_start;
    bool sign;
    bool done;
};

int trape_planner_init(struct axis_nc_t *axis_nc, uint32_t tp_num);

#endif
