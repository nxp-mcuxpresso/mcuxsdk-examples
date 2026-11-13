/*
 * Copyright 2026 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/* @brief This example demonstrates an RTSP/RTP MJPEG video streaming client over WiFi:
 *
 *   RTSP Server (PC) --> WiFi --> RTSP Source --> JPEG Decode --> Convert --> Display
 *
 * The board connects to the configured WiFi access point, then opens an RTSP
 * session to the PC server and continuously receives MJPEG frames, decoding
 * each one and displaying on screen.
 *
 * RTSP/RTP server setup on PC (MediaMTX + GStreamer):
 *   Step 1 - Start the RTSP server:
 *     ./mediamtx
 *   Step 2 - Capture from a USB webcam (/dev/video0) and publish as MJPEG over RTSP:
 *     gst-launch-1.0 v4l2src device=/dev/video0 \
 *       ! video/x-raw,width=1280,height=720,format=YUY2 \
 *       ! videorate \
 *       ! video/x-raw,framerate=20/1 \
 *       ! jpegenc \
 *       ! rtspclientsink location=rtsp://configGW_ADDR0.configGW_ADDR1.configGW_ADDR2.configGW_ADDR3:RTSP_SERVER_PORT/RTSP_STREAM_PATH protocols=udp
 *   where configGW_ADDRx, RTSP_SERVER_PORT and RTSP_STREAM_PATH are the values
 *   defined in test_config.h. This streams 720p MJPEG (YUV422) at 20 FPS.
 */

/* FreeRTOS kernel includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "timers.h"
#include "string.h"
#include "stdbool.h"
#include <stdio.h>

/* NXP includes. */
#include "fsl_device_registers.h"
#include "hal_log.h"
#include "pin_mux.h"
#include "clock_config.h"
#include "board.h"
#include "app.h"

#include "hal_debug.h"
#include "hal_os.h"
#include "hal_utils.h"

/* MPP includes */
#include "mpp_api.h"
#include "mpp_config.h"

#include "test_config.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/

/* pick CPU for image conversion by default */
#ifndef IMG_CONVERT_DEV_NAME
#define IMG_CONVERT_DEV_NAME "gfx_CPU"
#endif

/* pick CPU for image decoding by default */
#ifndef IMG_DECODE_DEV_NAME
#define IMG_DECODE_DEV_NAME "jpeg_CPU"
#endif

/* set this flag to 1 to perform image scaling to display dimensions */
#ifndef IMG_FULL_SCREEN
#define IMG_FULL_SCREEN 1
#endif

#ifndef APP_STRIPE_MODE
#define APP_STRIPE_MODE 0
#endif

/* in case of Remote-FB display (and not full-screen mode): update only the image region on screen */
#if ( defined(APP_DISPLAY_REMOTE_FB) && (APP_DISPLAY_REMOTE_FB == 1) && (IMG_FULL_SCREEN != 1))
#if ( SRC_IMAGE_WIDTH > APP_DISPLAY_WIDTH)
    #define DISP_BUF_WIDTH APP_DISPLAY_WIDTH
#else
    #define DISP_BUF_WIDTH SRC_IMAGE_WIDTH
#endif
#if ( SRC_IMAGE_HEIGHT > APP_DISPLAY_HEIGHT)
    #define DISP_BUF_HEIGHT APP_DISPLAY_HEIGHT
#else
    #define DISP_BUF_HEIGHT SRC_IMAGE_HEIGHT
#endif
#else   /* (APP_DISPLAY_REMOTE_FB == 1) && (IMG_FULL_SCREEN != 1)) */
    #define DISP_BUF_WIDTH APP_DISPLAY_WIDTH
    #define DISP_BUF_HEIGHT APP_DISPLAY_HEIGHT
#endif  /* (APP_DISPLAY_REMOTE_FB == 1) && (IMG_FULL_SCREEN != 1)) */

#define APP_NAME "camera_rtsp_mjpeg_view"

/* Print CPU load every STATS_PRINT_PERIOD_MS milliseconds. */
#ifndef STATS_PRINT_PERIOD_MS
#define STATS_PRINT_PERIOD_MS 3000
#endif

/* Total run duration before orderly shutdown (ms). */
#ifndef APP_DURATION_MS
#define APP_DURATION_MS (5u * 60u * 1000u)  /* 5 minutes */
#endif

typedef struct _args_t
{
    char display_name[32];
} args_t;

/*******************************************************************************
 * Variables declaration
 ******************************************************************************/
#define APP_DEFAULT_PRIO 1

/*******************************************************************************
 * Prototypes
 ******************************************************************************/
static void app_task(void *params);

/*******************************************************************************
 * Code
 ******************************************************************************/

/* Set params for image convert element */
static void set_img_convert_params(mpp_element_params_t *elem_params)
{
    memset(elem_params, 0, sizeof(mpp_element_params_t));

    elem_params->convert.dev_name = IMG_CONVERT_DEV_NAME;
    elem_params->convert.out_buf.height = DISP_BUF_HEIGHT;
    elem_params->convert.out_buf.width  = DISP_BUF_WIDTH;
    /* pixel format */
    elem_params->convert.pixel_format = APP_DISPLAY_FORMAT;
    /* scaling parameters */
    elem_params->convert.scale.width  = DISP_BUF_WIDTH;
    elem_params->convert.scale.height = DISP_BUF_HEIGHT;
    /* rotate */
    elem_params->convert.angle = APP_DISPLAY_LANDSCAPE_ROTATE;
    elem_params->convert.flip = FLIP_NONE;

    elem_params->convert.ops = MPP_CONVERT_COLOR;
    elem_params->convert.ops |= MPP_CONVERT_ROTATE;
    elem_params->convert.ops |= MPP_CONVERT_SCALE;
}

/* Stats structures filled by the MPP framework. */
static mpp_stats_t s_api_stats = {0};
static mpp_stats_t s_mpp_stats = {0};

int mpp_event_listener(mpp_t mpp, mpp_evt_t evt, void *evt_data, void *user_data)
{
    switch (evt)
    {
        case MPP_EVENT_INVALID:
        default:
            break;
    }
    return 0;
}

/*!
 * @brief Application entry point.
 */
int main(int argc, char *argv[])
{
    BaseType_t ret = pdFAIL;
    TaskHandle_t handle = NULL;

    /* Init board hardware. */
    BOARD_Init();

    MPP_LOG("****** %s ******", APP_NAME);
    MPP_LOG("");

    args_t *args = pvPortMalloc(sizeof(args_t));
    if (!args)
    {
        MPP_LOGE("Allocation failed");
        goto err;
    }

    strcpy(args->display_name, APP_DISPLAY_NAME);

    ret = xTaskCreate(
          app_task,
          "app_task",
          configMINIMAL_STACK_SIZE + 1000,
          (void *) args,
          APP_DEFAULT_PRIO,
          &handle);

err:
    if (pdPASS != ret)
    {
        MPP_LOGE("Failed to create app_task task");
        while (1);
    }

    vTaskStartScheduler();
    for (;;)
        vTaskSuspend(NULL);
    return 0;
}

static void app_task(void *params)
{
    int ret = 0;
    char rtsp_url[128];
    mpp_elem_handle_t convert_h = (mpp_elem_handle_t) NULL;

    args_t *args = (args_t *) params;
    if (args == NULL)
    {
        MPP_LOGE("ERROR: NULL parameters passed to app_task");
        goto err;
    }

    MPP_LOG("[%s]", mpp_get_version());

    mpp_api_params_t api_param;
    memset(&api_param, 0, sizeof(api_param));

#if ((defined APP_RC_CYCLE_INC) && (defined APP_RC_CYCLE_MIN))
    api_param.rc_cycle_inc = APP_RC_CYCLE_INC;
    api_param.rc_cycle_min = APP_RC_CYCLE_MIN;
 #endif

    api_param.stats = &s_api_stats;

    ret = mpp_api_init(&api_param);
    if (ret)
        goto err;

#ifdef ENABLE_WIFI
    /* Connect to WiFi; blocks until DHCP address obtained. */
    ret = mpp_wifi_netif_init(APP_WIFI_SSID, APP_WIFI_PSK);
    if (ret)
    {
        MPP_LOGE("Failed to initialize WiFi (ret=%d)", ret);
        goto err;
    }
#endif /* ENABLE_WIFI */

    /* Build the RTSP URL from test_config.h constants. */
    snprintf(rtsp_url, sizeof(rtsp_url), "rtsp://%d.%d.%d.%d:%d/" RTSP_STREAM_PATH,
             configGW_ADDR0, configGW_ADDR1, configGW_ADDR2, configGW_ADDR3,
             RTSP_SERVER_PORT);

    MPP_LOG("RTSP URL: %s", rtsp_url);

    mpp_t mp;
    mpp_params_t mpp_params;
    memset(&mpp_params, 0, sizeof(mpp_params));
    mpp_params.exec_flag = MPP_EXEC_RC;
    mpp_params.evt_callback_f = &mpp_event_listener;
    mpp_params.mask = MPP_EVENT_ALL;
    mpp_params.stats = &s_mpp_stats;
    mp = mpp_create(&mpp_params, &ret);
    if (mp == MPP_INVALID)
        goto err;

    /* Add RTSP source */
    mpp_rtspsrc_params_t rtspsrc_params;
    memset(&rtspsrc_params, 0, sizeof(rtspsrc_params));
    rtspsrc_params.rtsp_buffer_size = RTSP_BUF_SIZE;
    rtspsrc_params.rtsp_url         = rtsp_url;
    rtspsrc_params.width            = SRC_IMAGE_WIDTH;
    rtspsrc_params.height           = SRC_IMAGE_HEIGHT;
    rtspsrc_params.payload_type     = RTP_PAYLOAD_TYPE_JPEG;
    if (strcmp(IMG_DECODE_DEV_NAME, "jpeg_HW") == 0)
        rtspsrc_params.jpeg_dec_type = RTP_JPEG_DEC_HW;
    else
        rtspsrc_params.jpeg_dec_type = RTP_JPEG_DEC_SW;
    ret = mpp_rtspsrc_add(mp, &rtspsrc_params, NULL);
    if (ret)
    {
        MPP_LOGE("Failed to add RTSP source");
        goto err;
    }

    /* Add JPEG decode element */
    mpp_element_params_t elem_params;
    memset(&elem_params, 0, sizeof(mpp_element_params_t));
    elem_params.decode.dev_name  = IMG_DECODE_DEV_NAME;
    elem_params.decode.width     = SRC_IMAGE_WIDTH;
    elem_params.decode.height    = SRC_IMAGE_HEIGHT;
    if (strcmp(IMG_DECODE_DEV_NAME, "jpeg_CPU") == 0)
        elem_params.decode.out_format = MPP_PIXEL_BGR;
    else if (strcmp(IMG_DECODE_DEV_NAME, "jpeg_HW") == 0)
        elem_params.decode.out_format = MPP_PIXEL_YUYV;
    ret = mpp_element_add(mp, MPP_ELEMENT_IMG_DECODE, &elem_params, NULL);
    if (ret)
    {
        MPP_LOGE("Failed to add element DECODE");
        goto err;
    }

    /* Add element convert */
    set_img_convert_params(&elem_params);
    ret = mpp_element_add(mp, MPP_ELEMENT_CONVERT, &elem_params, &convert_h);
    if (ret)
    {
        MPP_LOGE("Failed to add element CONVERT");
        goto err;
    }

    /* Set display's parameters */
    mpp_display_params_t disp_params;
    memset(&disp_params, 0, sizeof(disp_params));
    disp_params.format = APP_DISPLAY_FORMAT;
    disp_params.width  = DISP_BUF_WIDTH;
    disp_params.height = DISP_BUF_HEIGHT;
    disp_params.stripe = (APP_STRIPE_MODE > 0) ? true : false;
    ret = mpp_display_add(mp, args->display_name, &disp_params);
    if (ret)
    {
        MPP_LOGE("Failed to add display %s", args->display_name);
        goto err;
    }

    ret = mpp_start(mp, 1, false);
    if (ret)
    {
        MPP_LOGE("Failed to start pipeline");
        goto err;
    }

    mpp_stats_enable(MPP_STATS_GRP_API);
    mpp_stats_enable(MPP_STATS_GRP_MPP);

    /* Periodically print CPU load and FPS stats; stop after APP_DURATION_MS. */
    uint32_t elapsed_ms = 0u;
    for (;;)
    {
        vTaskDelay(pdMS_TO_TICKS(STATS_PRINT_PERIOD_MS));
        elapsed_ms += STATS_PRINT_PERIOD_MS;

#if DISPLAY_CPU_LOAD
        mpp_stats_disable(MPP_STATS_GRP_API);
        MPP_LOG("CPU load: %u %%", s_api_stats.api.cpu_load);
        mpp_stats_enable(MPP_STATS_GRP_API);
#endif

#if DISPLAY_FPS
        mpp_stats_disable(MPP_STATS_GRP_MPP);
        MPP_LOG("FPS: %u  exec_time: %u ms",
               s_mpp_stats.mpp.fps, s_mpp_stats.mpp.mpp_exec_time);
        mpp_stats_enable(MPP_STATS_GRP_MPP);
#endif

#if (APP_DURATION_MS > 0)
        if (elapsed_ms >= (uint32_t)APP_DURATION_MS)
        {
            MPP_LOG("APP_DURATION_MS (%u ms) reached - stopping pipeline",
                   (unsigned)APP_DURATION_MS);
            break;
        }
#endif
    }

    /* Orderly pipeline shutdown. */
    mpp_stats_disable(MPP_STATS_GRP_API);
    mpp_stats_disable(MPP_STATS_GRP_MPP);
    ret = mpp_stop(mp);
    if (ret)
        MPP_LOGE("mpp_stop failed: %d", ret);
    ret = mpp_destroy(mp);
    if (ret)
        MPP_LOGE("mpp_destroy failed: %d", ret);
    mpp_api_ctl_tasks_destroy();

#ifdef ENABLE_WIFI
    /* Disconnect WiFi and stop the WLAN driver now that all MPP tasks
     * have been torn down and no more sockets are open. */
    mpp_wifi_netif_deinit();
#endif /* ENABLE_WIFI */

    MPP_LOG("%s done", APP_NAME);
    vTaskDelete(NULL);
    return;

err:
    for (;;)
    {
        MPP_LOGE("Error building application pipeline : ret %d", ret);
        vTaskSuspend(NULL);
    }
}
