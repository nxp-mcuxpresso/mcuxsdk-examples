/*
 * Copyright 2024-2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __CIA_402__H__
#define __CIA_402__H__
#include <inttypes.h>
#include <stdbool.h>
#include <axis_nc.h>
struct axis_t
{
    struct servo_t *servo;
    int axis_offset;
    uint16_t *controlword;
    uint16_t *statusword;
    uint8_t *op_mode;
    uint8_t *op_mode_display;
    uint32_t *targe_position;
    uint32_t *targe_velocity;
    uint32_t *actual_position;
    uint32_t *actual_velocity;
    int32_t current_position;
    int32_t current_velocity;
    struct axis_nc_t axis_nc;
};

#define PDO_write_control_word(axis, u16)   *((axis)->controlword) = (u16)
#define PDO_write_op_mode(axis, u8)         *((axis)->op_mode) = (u8)
#define PDO_write_targe_position(axis, u32) *((axis)->targe_position) = (u32)

#define PDO_read_control_word(axis)   *((axis)->controlword)
#define PDO_read_op_mode(axis)        *((axis)->op_mode)
#define PDO_read_targe_position(axis) *((axis)->targe_position)

#define PDO_read_status_word(axis)     *((axis)->statusword)
#define PDO_read_actual_position(axis) *((axis)->actual_position)
#define PDO_read_op_mode_display(axis) *((axis)->op_mode_display)
#define PDO_read_actual_velocity(axis) *((axis)->actual_velocity)

#define contrlword_shutdown(c)          (((c) | 0x6) & ~0x81)
#define contrlword_switch_on(c)         (((c) | 0x7) & ~0x88)
#define contrlword_disable_voltage(c)   ((c) & ~0x82)
#define contrlword_quick_stop(c)        (((c) | 0x2) & ~0x84)
#define contrlword_disable_operation(c) (((c) | 0x7) & ~0x88)
#define contrlword_enable_operation(c)  (((c) | 0xF) & ~0x80)
#define contrlword_fault_reset(c)       ((c) | 0x80)
#define contrlword_new_set_point(c)     ((c) | 0x10)
#define contrlword_new_set_point_imm(c) ((c) | 0x30)

typedef enum
{
    CIA402_NOT_READY_TO_SWITCH_ON,
    CIA402_SWITCH_ON_DISABLED,
    CIA402_READY_TO_SWITCH_ON,
    CIA402_SWITCHED_ON,
    CIA402_OPERATION_ENABLED,
    CIA402_QUICK_STOP_ACTIVE,
    CIA402_FAULT_REACTION_ACTIVE,
    CIA402_FAULT,
    CIA402_UNKNOWN
} cia402_state_t;

#define op_mode_no  0
#define op_mode_pp  1
#define op_mode_vl  2
#define op_mode_pv  3
#define op_mode_hm  6
#define op_mode_ip  7
#define op_mode_csp 8
#define op_mode_csv 9
#define op_mode_cst 10

int servo_pdo_remap(struct servo_t *servo);
int servo_pdo_activate_map(struct servo_t *servo);
bool cia402_axis_enable(struct axis_t *axis);
bool cia402_axis_init(struct axis_t *axis);
int general_pdo_mapping(uint16_t slave, uint16_t txPdoAssignIdx, uint16_t rxPdoAssignIdx);
#endif
