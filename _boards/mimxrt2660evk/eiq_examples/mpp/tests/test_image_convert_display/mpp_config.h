/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _MPP_CONFIG_H
#define _MPP_CONFIG_H

/* This header configures the MPP HAL and the application for the mimxrt2660evk board */

/*******************************************************************************
 * HAL configuration (Mandatory)
 ******************************************************************************/

/* Display: DCIF + MIPI-DSI + RK055MHD091A0 panel (720x1280, RGB565). */
#define HAL_ENABLE_DISPLAY
#define HAL_ENABLE_DISPLAY_DEV_DcifRk055        1

/* 2D image processing: gfx_CPU only for this test (no GPU dependency). */
#define HAL_ENABLE_2D_IMGPROC
#define HAL_ENABLE_GFX_DEV_Pxp                  0
#define HAL_ENABLE_GFX_DEV_Cpu                  0
#define HAL_ENABLE_GFX_DEV_FlexGPU            1

/**
 * VGLite heap size for MIMXRT1170 CM7.
 */
#define HAL_VGLITE_HEAP_SZ                    8912896 /* 8.5 MB */
#define HAL_VGLITE_BUFFER_ALIGN               64

/* Camera: not used by this test. */
#define HAL_ENABLE_CAMERA                       0

/* Inference: not used by this test. */
#define HAL_ENABLE_INFERENCE_TFLITE             0

/* Display max bytes per pixel - RGB565 = 2 bytes. */
#define HAL_DISPLAY_MAX_BPP                     2

/* Display frame buffers are linker-allocated (0) or at fixed PSRAM addresses (1) */
#define DEMO_BUFFER_FIXED_ADDRESS               0

/* Log level: ERR=0, INFO=1, DEBUG=2 */
#ifndef HAL_LOG_LEVEL
#define HAL_LOG_LEVEL 0
#endif

/* Mutex lock timeout: 5 seconds */
#define HAL_MUTEX_TIMEOUT_MS                    (5000)

/*******************************************************************************
 * Application configuration (Optional)
 ******************************************************************************/

/* Display device name must match the HAL registration string. */
#define APP_DISPLAY_NAME    "DcifRk055"
#define APP_DISPLAY_WIDTH   720
#define APP_DISPLAY_HEIGHT  1280
#define APP_DISPLAY_FORMAT  MPP_PIXEL_RGB565

/* RK055 panel is portrait (720x1280). No rotation needed for portrait images. */
#define APP_DISPLAY_LANDSCAPE_ROTATE ROTATE_0

/* Use gfx_GPU for the convert element */
#define IMG_CONVERT_GPU 1

/* No eLCDIF CRC on RT2660: use the software PISANO checksum */
#define ENABLE_PISANO_CHECKSUM          1

#endif /* _MPP_CONFIG_H */

