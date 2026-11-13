/*
 * Copyright 2025-2026 NXP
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

#define HAL_ENABLE_CAMERA
#define HAL_ENABLE_CAMERA_DEV_MipiOv5640      1
#define HAL_ENABLE_DISPLAY
#define HAL_ENABLE_DISPLAY_DEV_Lcdifv2Rk055   0
#define HAL_ENABLE_DISPLAY_DEV_Fbdev          1
#define HAL_ENABLE_2D_IMGPROC
#define HAL_ENABLE_GFX_DEV_Pxp                1
#define HAL_ENABLE_GFX_DEV_Cpu                1
#define HAL_ENABLE_GFX_DEV_GPU                1
#define HAL_ENABLE_JPEG_CPU                   1


/**
 * This is the inference HAL configuration
 */

/* disable inference engines */
#define HAL_ENABLE_INFERENCE_TFLITE           0

/**
 * VGLite heap size for MIMXRT1170 EVK.
 */
#define HAL_VGLITE_HEAP_SZ                    0x100000 /* 1 MB */
#define HAL_VGLITE_BUFFER_ALIGN               64

/* GPU chip ID for MIMXRT700EVK board.*/
#define HAL_GPU_CHIPID                        0x355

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

/* camera parameters */
#define APP_CAMERA_NAME    "MipiOv5640"
#define APP_CAMERA_WIDTH   1280
#define APP_CAMERA_HEIGHT  720
/* camera parameters (other supported values) */
#define APP_CAMERA_FORMAT MPP_PIXEL_BGRX

/* display parameters */
#define APP_DISPLAY_NAME                      "FBdev"
#define APP_DISPLAY_WIDTH                     720
#define APP_DISPLAY_HEIGHT                    1280
#define APP_DISPLAY_FORMAT                    MPP_PIXEL_RGB565

/* gfx parameters */
#define IMG_DECODE_DEV_NAME "jpeg_CPU"
/* Add an image convert element between the JPEG decoder and the compose
 * element. Needed on this board because the CPU JPEG decoder outputs BGR24,
 * which the compose backend cannot ingest directly; the convert produces an
 * RGB565 frame first. Boards whose decode output already matches their
 * compose backend can leave this undefined to skip the convert element.
 * This is only active when camera is not enabled */
#ifndef HAL_ENABLE_CAMERA
#define APP_ENABLE_CONVERT
#endif
/* Convert device used to turn the BGR24 output of the CPU JPEG decoder into a
 * format the PXP compose stage accepts. Neither the PXP device nor the VGLite
 * GPU (GC355 on this board) accept BGR24 as an input surface, so the CPU
 * graphics backend is used for this convert (it supports BGR24 -> RGB565 via
 * color_BGR888ToRGB). If left undefined, the test falls back to NULL so the
 * framework picks the first supported device. */
#define IMG_CONVERT_DEV_NAME "gfx_CPU"
/* Graphics backend used by the compose element. Compose is a sequence of
 * blits on every backend (PXP, VGLite GPU and CPU); the CPU backend is used
 * here so the whole decode -> convert -> compose chain stays on a backend
 * that supports the intermediate formats. If left undefined, the test falls
 * back to NULL (framework picks the board's preferred device). */
#define IMG_COMPOSE_DEV_NAME "gfx_PXP"



/* pipeline tasks parameters */
#define APP_RC_CYCLE_MIN 33
#define APP_RC_CYCLE_INC 10

/* other parameters */
/* rotation is needed to display in landscape because display RK055 is portrait */
#define APP_DISPLAY_LANDSCAPE_ROTATE          ROTATE_90

#endif /* _MPP_CONFIG_H */
