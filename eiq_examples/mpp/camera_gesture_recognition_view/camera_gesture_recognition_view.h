/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * @file    examples/camera_gesture_recognition_view/camera_gesture_recognition_view.h
 * @brief   Public interface for the gesture recognition pipeline task.
 *
 * Declares the command queue message types (gesture_app_cmd_t),
 * the pipeline state enum, the extern pipeline-step counter, and
 * the gesture_recognition_task() entry point.
 *
 * Included by both the standalone example (main.c) and the uc_flow
 * integration (cores/cm33_core0/mpp/mpp_cmds.c).
 */

#ifndef _CAMERA_GESTURE_RECOGNITION_VIEW_H_
#define _CAMERA_GESTURE_RECOGNITION_VIEW_H_

/* FreeRTOS kernel includes. */
#include "FreeRTOS.h"
#include "queue.h"
#include "fsl_shell.h"

/**
 * Commands that can be sent to gesture_recognition_task via its command queue.
 */
typedef enum {
    GESTURE_APP_CMD_START = 0, /* build/restart and start the gesture recognition pipeline */
    GESTURE_APP_CMD_STOP  = 1, /* stop the pipeline; optionally fully de-initialize it */
    GESTURE_APP_CMD_IMAGE = 2, /* change the static image fed into the pipeline (USE_STATIC_IMAGE only) */
} gesture_app_cmd_type_t;

/**
 * Command message sent to gesture_recognition_task.
 */
typedef struct {
    gesture_app_cmd_type_t type; /* command type */
    shell_handle_t shellHandle;  /* shell handle */
    union {
        bool logs_enabled;           /* START: if true, inference stats are printed periodically */
        bool deinit;                 /* STOP:  if true, fully de-initialize the pipeline after stopping */
        uint32_t image_index;        /* IMAGE: index of the static image to feed */
    };
} gesture_app_cmd_t;

/**
 * Pipeline lifecycle state reported back by gesture_recognition_task.
 * Used internally; exposed here so main.c can guard shell commands correctly.
 */
typedef enum {
    GESTURE_PIPELINE_STATE_IDLE    = 0, /* not yet initialized (or fully de-initialized) */
    GESTURE_PIPELINE_STATE_RUNNING = 1, /* pipeline built and running */
    GESTURE_PIPELINE_STATE_STOPPED = 2, /* pipeline built but stopped (can restart cheaply) */
} gesture_pipeline_state_t;

/**
 * @brief Gesture recognition FreeRTOS task.
 *
 * Polls a command queue (QueueHandle_t) passed as the task parameter.
 * On receipt of a GESTURE_APP_CMD_START command it builds the full pipeline
 * and starts it. If logs_enabled is set in the command, inference statistics
 * are printed every OUTPUT_PRINT_PERIOD_MS. A second START while the pipeline
 * is already running is silently ignored (the task prints an error via SHELL).
 * The task never blocks on the queue; when no command is pending and the
 * pipeline is not yet started it sleeps briefly before polling again.
 *
 * @param params  QueueHandle_t for the command queue (created by the caller).
 */
void gesture_recognition_task(void *params);

#ifdef USE_STATIC_IMAGE
/**
 * @brief Print the list of selectable static images on the shell.
 *
 * The currently fed image is marked with "(current)".
 *
 * @param shellHandle  shell handle used for printing.
 */
void gesture_static_image_list(shell_handle_t shellHandle);
#endif /* USE_STATIC_IMAGE */

#endif /* _CAMERA_GESTURE_RECOGNITION_VIEW_H_ */
