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

/* 2D image processing: FlexGPU and CPU backends; the GPU is the default */
#define HAL_ENABLE_2D_IMGPROC
#define HAL_ENABLE_GFX_DEV_Pxp                  0
#define HAL_ENABLE_GFX_DEV_Cpu                  1
#define HAL_ENABLE_GFX_DEV_FlexGPU            1

/* VGLite heap (m_ncache is 16 MB and also holds the camera buffers and the FlexGPU shared pool) */
#define HAL_VGLITE_HEAP_SZ                      4194304 /* 4 MB */
#define HAL_VGLITE_BUFFER_ALIGN                 64


/* Camera: ISI with OV5640 MIPI CSI-2 */
#define HAL_ENABLE_CAMERA                       1
#define HAL_ENABLE_CAMERA_DEV_IsiOv5640         1

/* Inference: use TFLite-Micro with the Neutron NPU backend. */
#define HAL_ENABLE_INFERENCE_TFLITE             1

/* minimum required arena size for persondetect converted for NPU */
#define HAL_TFLM_TENSOR_ARENA_SIZE_KB           550

/*
 * TFLite tensor arena buffer alignment requirement:
 * TFLite input buffer allocation is not dynamically controlled by the pipeline.
 * Thus, set HAL_TFLITE_BUFFER_ALIGN to 64B when using GPU backend as its output buffer
 * is 64B aligned.
 * Default value is 16Bytes.
 */
#define HAL_TFLITE_BUFFER_ALIGN                 64

/*
 * Enable this flag to define TFlite tensor arena non-cacheable.
 * Allocating tensor arena in non-cacheable memory may improve performance of
 * operators executed on NPU, but decreases performance on CPU.
 */
#define HAL_TENSOR_ARENA_NCACHE                 1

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

/* Camera: 640x480 RGB565 (the capture buffers are sized for it; RGB565 matches the display) */
#define APP_CAMERA_NAME     "IsiOv5640"
#define APP_CAMERA_WIDTH    640
#define APP_CAMERA_HEIGHT   480
#define APP_CAMERA_FORMAT   MPP_PIXEL_RGB565
#define APP_CAMERA_FPS      30

/* Display rotation: portrait display with landscape camera input */
#define APP_DISPLAY_LANDSCAPE_ROTATE ROTATE_90
#define APP_SRC_DISPLAY_FLIP FLIP_NONE

/* detection boxes params */
/* maximum number of boxes stored in RAM by APP (1box ~= 16B) */
#define APP_MAX_BOXES 10000

/* 2D backend used by the CONVERT elements */
#define APP_GFX_BACKEND_NAME "gfx_GPU"

/* The rotated camera frame is scaled to the display size */
#define SCALED_VIEW

/* Neutron-converted persondetect model with the NEUTRON_GRAPH custom-op resolver */
#define APP_USE_NEUTRON256_MODEL
#define APP_TFLITE_PERSONDETECT_DATA "persondetect_160_128_npu256_tflite.h"
#define APP_TFLITE_PERSONDETECT_INFO "persondetect_160_128_tflite_info.h"

#endif /* _MPP_CONFIG_H */
