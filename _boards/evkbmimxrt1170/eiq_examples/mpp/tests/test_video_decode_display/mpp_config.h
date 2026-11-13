/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _MPP_CONFIG_H
#define _MPP_CONFIG_H

/* This header configures the MPP HAL and the application according to the board model */

/*******************************************************************************
 * HAL configuration (Mandatory)
 ******************************************************************************/
/* Set here all the static configuration of the Media Processing Pipeline HAL */

/**
 * This is the evkbmimxrt1170 board configuration
 * Disabling HAL of unused/missing devices saves memory
 */

#define HAL_ENABLE_DISPLAY
#define HAL_ENABLE_DISPLAY_DEV_Lcdifv2Rk055   1
#define HAL_ENABLE_2D_IMGPROC
#define HAL_ENABLE_GFX_DEV_Pxp                1
#define HAL_ENABLE_GFX_DEV_Cpu                0
#define HAL_ENABLE_GFX_DEV_GPU                0
#define HAL_ENABLE_STORAGE
#define HAL_ENABLE_FILE_SOURCE
#define HAL_ENABLE_H264_DECODER

/**
 * This is the inference HAL configuration
 */

/* disable inference engines */
#define HAL_ENABLE_INFERENCE_TFLITE           0
#define HAL_ENABLE_INFERENCE_GLOW             0
#define HAL_ENABLE_INFERENCE_DVRT             0

/**
 * This is the PXP HAL configuration
 */

/* Workaround for the PXP bug where BGR888 is output instead of RGB888 [MPP-97] */
#define HAL_PXP_WORKAROUND_OUT_RGB            1

/**
 * This is the display HAL configuration
 */

/* The display max byte per pixel */
#define HAL_DISPLAY_MAX_BPP                   4


/* Log level configuration
 * ERR:   0
 * INFO:  1
 * DEBUG: 2
 * FULL:  3 (all logs with func:line)
 * Kconfig FORCE_HAL_LOG_LEVEL, when enabled, takes precedence over this
 * value and over -DHAL_LOG_LEVEL (build_mpp.py -d).
 */
#ifndef HAL_LOG_LEVEL
#define HAL_LOG_LEVEL                         0
#endif

/**
 *  Mutex lock timeout definition
 *  An arbitrary default value is defined to 5 seconds
 *  value unit should be milliseconds
 * */
#define HAL_MUTEX_TIMEOUT_MS   (5000)

/*******************************************************************************
 * Application configuration (Optional)
 ******************************************************************************/

/* Set here all the static configuration of the Application */

/* display parameters */
#define APP_DISPLAY_NAME                      "Lcdifv2Rk055"
#define APP_DISPLAY_WIDTH                     720
#define APP_DISPLAY_HEIGHT                    1280
#define APP_DISPLAY_FORMAT                    MPP_PIXEL_RGB565

/* other parameters */
/* rotation is needed to display in landscape because display RK055 is portrait */
#define APP_DISPLAY_LANDSCAPE_ROTATE          ROTATE_90

#define APP_RC_CYCLE_INC 1
#define APP_RC_CYCLE_MIN 1

#ifndef ENABLE_FB_CHEKSUM
#define ENABLE_FB_CHEKSUM                     0
#endif

#define IMG_DECODE_DEV_NAME "h264_SW"

#ifdef OPENH264
/* openh264 usage needs a deeper stack */
#define CONFIG_MPP_RC_TASK_STACK_SIZE         2048
#endif /* OPENH264 */

#endif /* _MPP_CONFIG_H */
