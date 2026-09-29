/*
 * Copyright 2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __CIA_402__H__
#define __CIA_402__H__
#include <inttypes.h>
#include <stdbool.h>

#include "axis_nc.h"

#define status_word_offset 0
#define actual_position_offset 2
#define actual_velocity_offset 6
#define op_mode_display_offset 10

#define control_word_offset 0
#define target_position_offset 2
#define target_velocity_offset 6
#define op_mode_offset 10

#define txpdos_axis_size 12 
#define rxpdos_axis_size  12

#define PDO_write_control_word(si, value) 		*((uint16 *)((si)->output_offset + control_word_offset)) = (value)
#define PDO_write_op_mode(si, value) 			*((uint16 *)((si)->output_offset + op_mode_offset)) = (value)
#define PDO_write_targe_position(si, value) 	*((int32 *)((si)->output_offset + target_position_offset)) = (value)

#define PDO_read_control_word(si) 		*((uint16 *)((si)->output_offset + control_word_offset))
#define PDO_read_op_mode(si) 			*((uint16 *)((si)->output_offset + op_mode_offset))
#define PDO_read_targe_position(si) 	*((uint32 *)((si)->output_offset + target_position_offset))

#define PDO_read_status_word(si) 		*((uint16 *)((si)->input_offset + status_word_offset))
#define PDO_read_actual_position(si) 	*((uint32 *)((si)->input_offset + actual_position_offset))
#define PDO_read_op_mode_display(si) 	*((uint16 *)((si)->input_offset + op_mode_display_offset))
#define PDO_read_actual_velocity(si) 	*((uint32 *)((si)->input_offset + actual_velocity_offset))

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

#define    op_mode_no   0
#define    op_mode_pp   1
#define    op_mode_vl   2
#define    op_mode_pv   3
#define    op_mode_hm   6
#define    op_mode_ip   7
#define    op_mode_csp  8
#define    op_mode_csv  9
#define    op_mode_cst  10

int servo_pdo_remap(struct servo_t *servo);
int servo_pdo_activate_map(struct servo_t *servo);
bool cia402_enable_axis(struct axis_t *axis);
#endif

