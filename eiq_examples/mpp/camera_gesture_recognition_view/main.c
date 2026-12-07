/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * @file    examples/camera_gesture_recognition_view/main.c
 * @brief   Entry point for the gesture recognition example.
 *
 * Sets up the FreeRTOS scheduler, creates the one-shot init task that
 * initializes the FSL shell and spawns gesture_recognition_task, then
 * hands control to the scheduler. The actual pipeline logic lives in
 * camera_gesture_recognition_view.c.
 *
 * When integrated into the uc_flow demo (MPP_USE_VGLITE_GPU_SERVER path),
 * this file is NOT linked; APP_MppCmds_Register() in mpp_cmds.c handles
 * task creation and the shell commands instead.
 */

/* FreeRTOS kernel includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "stdbool.h"
#include "string.h"
#include "stdlib.h"

/* NXP includes. */
#include "hal_log.h"
#include "board.h"
#include "app.h"

/* Shell includes. */
#include "fsl_shell.h"

#include "camera_gesture_recognition_view.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/

/** Default priority for application tasks. */
#define APP_DEFAULT_PRIO        1

/** Depth of the gesture application command queue. */
#define GESTURE_CMD_QUEUE_DEPTH 4

/*******************************************************************************
 * Prototypes
 ******************************************************************************/
shell_status_t start_gesture_handler(shell_handle_t shellHandle, int32_t argc, char **argv);
shell_status_t stop_gesture_handler(shell_handle_t shellHandle, int32_t argc, char **argv);
#ifdef USE_STATIC_IMAGE
shell_status_t change_image_handler(shell_handle_t shellHandle, int32_t argc, char **argv);
#endif
static void app_init_task(void *params);

/*******************************************************************************
 * Variables
 ******************************************************************************/

/* Shell handle buffer - must be 4-byte aligned. */
SDK_ALIGN(static uint8_t s_shellHandleBuffer[SHELL_HANDLE_SIZE], 4);
static shell_handle_t s_shellHandle;

/* Serial handle provided by the board layer. */
extern serial_handle_t g_serialHandle;

/* Command queue shared between shell handler and gesture task. */
static QueueHandle_t s_cmd_queue;

/* Current pipeline state - mirrors gesture_recognition_task internal state. */
static gesture_pipeline_state_t s_pipeline_state = GESTURE_PIPELINE_STATE_IDLE;

/*******************************************************************************
 * Shell command definitions
 ******************************************************************************/
SHELL_COMMAND_DEFINE(start_gesture,
        "\r\n\"start_gesture\": start_gesture [logs]\r\n"
        "    logs - (optional) 1 to enable inference stats output, 0 to disable (default: 0)\r\n",
        start_gesture_handler,
        SHELL_IGNORE_PARAMETER_COUNT);
SHELL_COMMAND_DEFINE(stop_gesture,
        "\r\n\"stop_gesture\": stop_gesture [deinit]\r\n"
        "    deinit - (optional) 1 to fully de-initialize the pipeline, 0 to only stop it (default: 0)\r\n"
        "             A stopped pipeline can be restarted cheaply with start_gesture.\r\n"
        "             A de-initialized pipeline prints heap stats and frees all resources.\r\n",
        stop_gesture_handler,
        SHELL_IGNORE_PARAMETER_COUNT);
#ifdef USE_STATIC_IMAGE
SHELL_COMMAND_DEFINE(image,
        "\r\n\"image\": image <index>\r\n"
        "    index - index of the static image to feed into the pipeline\r\n"
        "            (use \"image list\" to show the available images)\r\n",
        change_image_handler,
        1);
#endif

/*******************************************************************************
 * Shell command handlers
 ******************************************************************************/

shell_status_t start_gesture_handler(shell_handle_t shellHandle, int32_t argc, char **argv)
{
    if (s_pipeline_state == GESTURE_PIPELINE_STATE_RUNNING) {
        MPP_LOG("App already running");
        return kStatus_SHELL_Error;
    }

    bool logs = (argc > 1) && (argv[1] != NULL) &&
                ((strcmp(argv[1], "1") == 0) || (strcmp(argv[1], "true") == 0));

    gesture_app_cmd_t cmd;
    cmd.type         = GESTURE_APP_CMD_START;
    cmd.logs_enabled = logs;
    /* Pass the shell handle so gesture_recognition_task can redraw the prompt.
     * All messages go through MPP_LOG (debug console) so the UART has a single
     * log writer, as in camera_usb_final_fr_app_view. */
    cmd.shellHandle  = shellHandle;

    if (xQueueSend(s_cmd_queue, &cmd, 0) != pdTRUE) {
        MPP_LOG("Failed to send command to gesture task");
        return kStatus_SHELL_Error;
    }

    s_pipeline_state = GESTURE_PIPELINE_STATE_RUNNING;
    MPP_LOG("OK");
    return kStatus_SHELL_Success;
}

shell_status_t stop_gesture_handler(shell_handle_t shellHandle, int32_t argc, char **argv)
{
    if (s_pipeline_state == GESTURE_PIPELINE_STATE_IDLE) {
        MPP_LOG("App not initialized");
        return kStatus_SHELL_Error;
    }

    if (s_pipeline_state == GESTURE_PIPELINE_STATE_STOPPED) {
        MPP_LOG("App already stopped");
        return kStatus_SHELL_Error;
    }

    bool deinit = (argc > 1) && (argv[1] != NULL) &&
                  ((strcmp(argv[1], "1") == 0) || (strcmp(argv[1], "true") == 0));

    gesture_app_cmd_t cmd;
    cmd.type         = GESTURE_APP_CMD_STOP;
    cmd.deinit       = deinit;
    /* Pass the shell handle so gesture_recognition_task can redraw the prompt.
     * All messages go through MPP_LOG (debug console) so the UART has a single
     * log writer, as in camera_usb_final_fr_app_view. */
    cmd.shellHandle  = shellHandle;

    if (xQueueSend(s_cmd_queue, &cmd, 0) != pdTRUE) {
        MPP_LOG("Failed to send stop command to gesture task");
        return kStatus_SHELL_Error;
    }

    s_pipeline_state = deinit ? GESTURE_PIPELINE_STATE_IDLE : GESTURE_PIPELINE_STATE_STOPPED;
    MPP_LOG("OK");
    return kStatus_SHELL_Success;
}

#ifdef USE_STATIC_IMAGE
shell_status_t change_image_handler(shell_handle_t shellHandle, int32_t argc, char **argv)
{
    if ((argc < 2) || (argv[1] == NULL)) {
        MPP_LOG("Please provide an image index");
        return kStatus_SHELL_Error;
    }

    if (strcmp(argv[1], "list") == 0) {
        MPP_LOG("Available static images:");
        gesture_static_image_list(shellHandle);
        return kStatus_SHELL_Success;
    }

    char *endptr;
    long index = strtol(argv[1], &endptr, 10);
    if ((*endptr != '\0') || (index < 0)) {
        MPP_LOG("Provided image index is not a valid number");
        return kStatus_SHELL_Error;
    }

    gesture_app_cmd_t cmd;
    cmd.type         = GESTURE_APP_CMD_IMAGE;
    cmd.image_index  = (uint32_t)index;
    cmd.shellHandle  = shellHandle;

    /* range check is done by the gesture task which owns the image list */
    if (xQueueSend(s_cmd_queue, &cmd, 0) != pdTRUE) {
        MPP_LOG("Failed to send image command to gesture task");
        return kStatus_SHELL_Error;
    }

    return kStatus_SHELL_Success;
}
#endif /* USE_STATIC_IMAGE */

/*******************************************************************************
 * Init task - runs after scheduler starts, initializes shell and gesture task
 ******************************************************************************/

static void app_init_task(void *params)
{
    (void)params;
    BaseType_t ret;
    TaskHandle_t gesture_handle = NULL;

    /* Create the command queue passed to gesture_recognition_task. */
    s_cmd_queue = xQueueCreate(GESTURE_CMD_QUEUE_DEPTH, sizeof(gesture_app_cmd_t));
    if (s_cmd_queue == NULL) {
        MPP_LOGE("Failed to create gesture command queue");
        goto err;
    }

    /* Create the gesture recognition task. */
    ret = xTaskCreate(
          gesture_recognition_task,
          "gesture_task",
          configMINIMAL_STACK_SIZE + 1000,
          (void *)s_cmd_queue,
          APP_DEFAULT_PRIO,
          &gesture_handle);

    if (ret != pdPASS) {
        MPP_LOGE("Failed to create gesture_recognition_task");
        goto err;
    }

    /* Initialize shell - must be called after vTaskStartScheduler because
     * the serial manager uses FreeRTOS synchronization primitives. */
    s_shellHandle = (shell_handle_t)&s_shellHandleBuffer[0];
    if (kStatus_SHELL_Success != SHELL_Init(s_shellHandle, g_serialHandle, "cm33_core0>> ")) {
        MPP_LOGE("Shell initialization failed");
        goto err;
    }

    /* Start the app by default. */
    gesture_app_cmd_t cmd;
    cmd.type         = GESTURE_APP_CMD_START;
    cmd.logs_enabled = false;
    /* Pass the shell handle so gesture_recognition_task can redraw the prompt.
     * All messages go through MPP_LOG (debug console) so the UART has a single
     * log writer, as in camera_usb_final_fr_app_view. */
    cmd.shellHandle  = s_shellHandle;
    if (xQueueSend(s_cmd_queue, &cmd, 0) != pdTRUE) {
        MPP_LOGE("Failed to send command to gesture task");
        goto err;
    }
    s_pipeline_state = GESTURE_PIPELINE_STATE_RUNNING;

    /* Register shell commands. */
    SHELL_RegisterCommand(s_shellHandle, SHELL_COMMAND(start_gesture));
    SHELL_RegisterCommand(s_shellHandle, SHELL_COMMAND(stop_gesture));
#ifdef USE_STATIC_IMAGE
    SHELL_RegisterCommand(s_shellHandle, SHELL_COMMAND(image));
#endif

    /* Init task done - suspend itself. */
    vTaskSuspend(NULL);
    return;

err:
    for (;;)
        vTaskSuspend(NULL);
}

/*******************************************************************************
 * Application entry point
 ******************************************************************************/

/*!
 * @brief Application entry point.
 */
int main(void)
{
    BaseType_t ret;

    /* Init board hardware. */
    BOARD_Init();

    /* Create the init task that will set up the shell and gesture task
     * once the FreeRTOS scheduler is running. */
    ret = xTaskCreate(
          app_init_task,
          "init_task",
          configMINIMAL_STACK_SIZE + 256,
          NULL,
          APP_DEFAULT_PRIO + 1,
          NULL);

    if (ret != pdPASS) {
        MPP_LOGE("Failed to create init task");
        while (1);
    }

    vTaskStartScheduler();
    for (;;)
        vTaskSuspend(NULL);
    return 0;
}
