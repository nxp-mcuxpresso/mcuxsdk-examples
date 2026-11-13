/*
 * Copyright 2025-2026 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/* FreeRTOS kernel includes. */
#include "FreeRTOS.h"
#include "atomic.h"
#include "task.h"
#include "queue.h"
#include "timers.h"

#include "string.h"
#include "stdbool.h"
#include "stdio.h"

/* NXP includes. */
#include "fsl_device_registers.h"
#include "hal_log.h"
#include "pin_mux.h"
#include "clock_config.h"
#include "board.h"
#include "app.h"

/* Shell includes */
#include "fsl_shell.h"

/* RPMSG includes */
#include "rpmsg_lite.h"

/* MPP App includes */
#include "mpp_api.h"
#include "mpp_app_task_notify.h"
#include "app_msg.h"
#include "app_types.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/
#define CONTROL_RECV_QUEUE_SIZE     8

/*******************************************************************************
 * Prototypes
 ******************************************************************************/
shell_status_t start(shell_handle_t shellHandle, int32_t argc, char **argv);
shell_status_t stop(shell_handle_t shellHandle, int32_t argc, char **argv);
shell_status_t register_person(shell_handle_t shellHandle, int32_t argc, char **argv);
#ifdef USE_STATIC_IMAGE
shell_status_t change_image(shell_handle_t shellHandle, int32_t argc, char **argv);
extern void mpp_static_image_list(shell_handle_t shellHandle);
#endif

static void ctrl_task(void *params);
extern void mpp_app_start(mpp_app_params_t *params);
void ctrl_task_notify(uint8_t cmd, msg_t* para);

/*******************************************************************************
 * Variables declaration
 ******************************************************************************/
/* shell & serial handlers */
static shell_handle_t s_shellHandle;
extern serial_handle_t g_serialHandle;

static TaskHandle_t ctrl_task_handle = NULL;
QueueHandle_t ctrl_queue_recv = NULL;

static uint32_t crt_mpp_state = 0;

/* shell functions */
/* The handle should be 4 byte aligned, because unaligned access isn't be supported on some devices.*/
SDK_ALIGN(static uint8_t s_shellHandleBuffer[SHELL_HANDLE_SIZE], 4);

/* define shell commands */
SHELL_COMMAND_DEFINE(start,
        "\r\n\"start\": start <target>\r\n"
        "    target - Choose from [display, fr]\r\n"
        "        - if target = display, start only the display\r\n"
        "        - if target = fr, start face recognition and display\r\n",
        start,
        1);
SHELL_COMMAND_DEFINE(stop,
         "\r\n\"stop\": stop <target>\r\n"
         "    target - Choose from [display, fr]\r\n"
         "        - if target = display, both display and face detection are stopped\r\n"
         "        - if target = fr, stop face recognition\r\n"
         "             (display will still remain active)\r\n",
        stop,
        1);
SHELL_COMMAND_DEFINE(add,
        "\r\n\"add\": add <name> <timeout>\r\n"
        "    name - name of person you want to register\r\n"
        "    timeout - timeout in seconds for registration process\r\n",
        register_person,
        2);
#ifdef USE_STATIC_IMAGE
SHELL_COMMAND_DEFINE(image,
        "\r\n\"image\": image <index>\r\n"
        "    index - index of the static image to feed into the pipeline\r\n"
        "            (use \"image list\" to show the available images)\r\n",
        change_image,
        1);
#endif

/*******************************************************************************
 * Code
 ******************************************************************************/
void ctrl_task_notify(uint8_t cmd, msg_t* para)
{
    if (para == NULL) {
        para = (msg_t*)pvPortMalloc(sizeof(msg_t));
        para->msgID = cmd;
    }else{
        para->msgID = cmd;
    }

    if (ctrl_queue_recv == NULL)
    {
        MPP_LOGE("Error: Control task queue not initialized");
        vPortFree(para);
        return;
    }

    if (__get_IPSR() == 0)
    {
        xQueueSend( ctrl_queue_recv, &para, portMAX_DELAY );
    }
    else
    {
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        xQueueSendFromISR( ctrl_queue_recv, &para, &xHigherPriorityTaskWoken );
        if (xHigherPriorityTaskWoken)
        {
            portYIELD_FROM_ISR( xHigherPriorityTaskWoken );
        }
    }
}

shell_status_t start(shell_handle_t shellHandle, int32_t argc, char **argv)
{
    if (argc > 0)
    {
        if (argv[1] != NULL)
        {
            // Check the target argument
            if (strcmp(argv[1], "display") == 0)
            {
                if ((crt_mpp_state == MPP_TASK_FR_ENABLE_LCD_ON) || (crt_mpp_state == MPP_TASK_FR_DISABLE_LCD_ON))
                {
                    MPP_LOG("Display is already running.");
                    return kStatus_SHELL_Error;
                }
                crt_mpp_state = MPP_TASK_FR_DISABLE_LCD_ON;
                mpp_task_notify(MPP_TASK_FR_DISABLE_LCD_ON, NULL);
            }
            else if (strcmp(argv[1], "fr") == 0)
            {
                if (crt_mpp_state == MPP_TASK_FR_ENABLE_LCD_ON)
                {
                    MPP_LOG("Face recognition is already running.");
                    return kStatus_SHELL_Error;
                }
                crt_mpp_state = MPP_TASK_FR_ENABLE_LCD_ON;
                mpp_task_notify(MPP_TASK_FR_ENABLE_LCD_ON, NULL);
            }
            else
            {
                MPP_LOGE("Invalid target. Choose from [display, fr]");
                return kStatus_SHELL_Error;
            }
        }
        else
        {
            // If no specific target, start both display and face recognition
            MPP_LOGE("Bad parameter combination for command start: argc=%d, argv[1]=NULL", argc);
            return kStatus_SHELL_Error;
        }
    }
    else
    {
        MPP_LOGE("Target parameter not provided. Run help to see the list of arguments", argc);
        return kStatus_SHELL_Error;
    }

    return kStatus_SHELL_Success;
}

shell_status_t stop(shell_handle_t shellHandle, int32_t argc, char **argv)
{
    if (argc > 0)
    {
        if (argv[1] != NULL)
        {
            // Check the target argument
            if (strcmp(argv[1], "fr") == 0)
            {
                if ((crt_mpp_state == MPP_TASK_FR_DISABLE_LCD_ON) || (crt_mpp_state == MPP_TASK_FR_DISABLE_LCD_OFF))
                {
                    MPP_LOG("Face recognition is already stopped.");
                    return kStatus_SHELL_Error;
                }
                crt_mpp_state = MPP_TASK_FR_DISABLE_LCD_ON;
                mpp_task_notify(MPP_TASK_FR_DISABLE_LCD_ON, NULL);
            }
            else if (strcmp(argv[1], "display") == 0)
            {
                if (crt_mpp_state == MPP_TASK_FR_DISABLE_LCD_OFF)
                {
                    MPP_LOG("Both display and face recognition are already stopped.");
                    return kStatus_SHELL_Error;
                }
                crt_mpp_state = MPP_TASK_FR_DISABLE_LCD_OFF;
                mpp_task_notify(MPP_TASK_FR_DISABLE_LCD_OFF, NULL);
            }
            else
            {
                MPP_LOGE("Invalid target. Choose from [display, fr]");
                return kStatus_SHELL_Error;
            }
        }
        else
        {
            // If no specific target, start both display and face recognition
            MPP_LOGE("Bad parameter combination for command stop: argc=%d, argv[1]=NULL", argc);
            return kStatus_SHELL_Error;
        }
    }
    else
    {
        MPP_LOGE("Target parameter not provided. Run help to see the list of arguments", argc);
        return kStatus_SHELL_Error;
    }

    return kStatus_SHELL_Success;
}

shell_status_t register_person(shell_handle_t shellHandle, int32_t argc, char **argv)
{
    if (argc > 1)
    {
        if (argv[1] != NULL)
        {
            MPP_LOG("Person name: %s", argv[1]);
        }
        else
        {
            MPP_LOGE("argv[1] is null");
            return kStatus_SHELL_Error;
        }
        if (argv[2] != NULL)
        {
            MPP_LOG("Timeout: %s seconds", argv[2]);
        }
        else
        {
            MPP_LOGE("argv[2] is null");
            return kStatus_SHELL_Error;
        }
    }
    else
    {
        MPP_LOGE("Please provide a name and timeout for registration.");
        return kStatus_SHELL_Error;
    }

    char *name = argv[1];
    char *timeout = argv[2];
    char *endptr;
    int num = (int) strtol(timeout, &endptr, 10);

    if (*endptr != '\0')
    {
        MPP_LOGE("Provided timeout value is not a valid number");
        return kStatus_SHELL_Error;
    }

    msg_t *cmd = (msg_t *) pvPortMalloc(sizeof(msg_t));
    strncpy(cmd->reg_payload.name, name, NAME_SIZE - 1);
    cmd->reg_payload.timeout = num; // (num is provided in seconds)

    mpp_task_notify(MPP_TASK_FACE_REG_REQ, cmd);
    crt_mpp_state = MPP_TASK_FR_ENABLE_LCD_ON;

    return kStatus_SHELL_Success;
}

#ifdef USE_STATIC_IMAGE
shell_status_t change_image(shell_handle_t shellHandle, int32_t argc, char **argv)
{
    if ((argc < 2) || (argv[1] == NULL))
    {
        MPP_LOG("Please provide an image index.");
        return kStatus_SHELL_Error;
    }

    if (strcmp(argv[1], "list") == 0)
    {
        (void)SHELL_Printf(shellHandle, "Available static images:\r\n");
        mpp_static_image_list(shellHandle);
        return kStatus_SHELL_Success;
    }

    char *endptr;
    long index = strtol(argv[1], &endptr, 10);
    if ((*endptr != '\0') || (index < 0))
    {
        MPP_LOGE("Provided image index is not a valid number");
        return kStatus_SHELL_Error;
    }

    msg_t *cmd = (msg_t *) pvPortMalloc(sizeof(msg_t));
    if (cmd == NULL)
    {
        MPP_LOGE("Allocation failed");
        return kStatus_SHELL_Error;
    }
    cmd->img_payload.index = (uint32_t) index;

    /* range check is done by the MPP task which owns the image list */
    mpp_task_notify(MPP_TASK_STATIC_IMAGE_CHANGE, cmd);

    return kStatus_SHELL_Success;
}
#endif /* USE_STATIC_IMAGE */

 /*!
 * @brief App control task
 */

static void ctrl_task(void *params)
{
    (void) params;
    msg_t *recv_cmd;
    BaseType_t ret = pdFALSE;
    mpp_app_params_t mpp_params = {0};

    ctrl_queue_recv = xQueueCreate(CONTROL_RECV_QUEUE_SIZE, sizeof(msg_t *));
    if (ctrl_queue_recv == NULL) {
        MPP_LOGE("Failed to create control queue");
        goto err;
    }
    MPP_LOG("Created control receive queue");

        /* Init SHELL */
    s_shellHandle = (shell_handle_t)&s_shellHandleBuffer[0];

    char *propmt_text = "face_reco_control >";

    if (kStatus_SHELL_Success != SHELL_Init(s_shellHandle, g_serialHandle, propmt_text))
    {
        MPP_LOGE("Shell initialization failed!");
        goto err;
    }

    /* Add new command to commands list */
    /* Definition of shell commands */
    SHELL_RegisterCommand(s_shellHandle, SHELL_COMMAND(start));
    SHELL_RegisterCommand(s_shellHandle, SHELL_COMMAND(stop));
    SHELL_RegisterCommand(s_shellHandle, SHELL_COMMAND(add));
#ifdef USE_STATIC_IMAGE
    SHELL_RegisterCommand(s_shellHandle, SHELL_COMMAND(image));
#endif

    /* Start MPP task */
    mpp_params.recognition_threshold = 0.0f;
    mpp_app_start(&mpp_params);

    for (;;)
    {
        ret = xQueueReceive(ctrl_queue_recv, &recv_cmd, portMAX_DELAY );
        if (ret != pdPASS )
        {
            MPP_LOGE("Got error %d while receiving message from queue", ret);
            continue;
        }

        switch (recv_cmd->msgID)
        {
            case CTRL_TASK_FACE_DETECTED:
                /* PRINTF("Face detected, processing...\n\r"); */
                break;

            case CTRL_TASK_FACE_RECOGNIZED:
                MPP_LOG("[CTRL] Recognized %s, similarity %d", recv_cmd->fr_payload.name, recv_cmd->fr_payload.similarity);
                break;
            
            case CTRL_TASK_FACE_NOT_RECOGNIZED:
                 /* PRINTF("Face not recognized \r\nPlease use command add <name> to register new face\r\n"); */
                break;

            case CTRL_TASK_FACE_REG_COMPLETE:
                crt_mpp_state = MPP_TASK_FR_DISABLE_LCD_ON;
                MPP_LOG("[CTRL] Face registered");
                break;

            case CTRL_TASK_FACE_REG_TIMEOUT:
                crt_mpp_state = MPP_TASK_FR_DISABLE_LCD_ON;
            	MPP_LOGE("[CTRL] Face registration timeout");
            	break;

            default:
                MPP_LOGE("[CTRL] Unknown command received (%d)", recv_cmd->msgID);
                break;
        }

        if (recv_cmd != NULL)
        {
            vPortFree(recv_cmd);
        }
    }

err:
    for (;;) {
        MPP_LOGE("Error running control task : ret %d", ret);
        vTaskSuspend(NULL);
    }
}

 /*!
 * @brief Application entry point.
 */

int main(void)
{
    BaseType_t ret = pdFAIL;

    /* Init board hardware. */
    BOARD_Init();

    ret = xTaskCreate(
        ctrl_task,
        "ctrl_task",
        configMINIMAL_STACK_SIZE + 128,
        NULL,
        2,
        &ctrl_task_handle);

    if (ret != pdPASS)
    {
        MPP_LOGE("Failed to create control task");
    }

    /* start scheduler */
    vTaskStartScheduler();
    for (;;)
        vTaskSuspend(NULL);

    return 0;
}