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
 * This is the mimxrt700evk board configuration
 * Disabling HAL of unused/missing devices saves memory
 */

#define HAL_ENABLE_DISPLAY
#define HAL_ENABLE_DISPLAY_DEV_Lcdifv2Rk055   1
#define HAL_ENABLE_2D_IMGPROC
#define HAL_ENABLE_GFX_DEV_Pxp                0
#define HAL_ENABLE_GFX_DEV_Cpu                0
#define HAL_ENABLE_GFX_DEV_GPU                1

/**
 * This is the inference HAL configuration
 */

/* enable TFlite */
#define HAL_ENABLE_INFERENCE_TFLITE 1

/*
 * Enable this flag to define TFlite tensor arena non-cacheable.
 * Allocating tensor arena in non-cacheable memory may improve performance of
 * operators executed on NPU, but decreases performance on CPU.
 */
#define HAL_TENSOR_ARENA_NCACHE    1

/*
 * TFLite tensor arena buffer alignment requirement:
 * TFLite input buffer allocation is not dynamically controlled by the pipeline.
 * Thus, set HAL_TFLITE_BUFFER_ALIGN to 64B when using GPU backend as its output buffer
 * is 64B aligned.
 * Default value is 16Bytes.
 */
#define HAL_TFLITE_BUFFER_ALIGN               64

/**
 * VGLite heap size for MIMXRT700 EVK.
 */
#define HAL_VGLITE_HEAP_SZ                    0x100000 /* 1 MB */
#define HAL_VGLITE_BUFFER_ALIGN               64

/* GPU chip ID for MIMXRT700EVK board.*/
#define HAL_GPU_CHIPID                        0x555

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

/* gfx parameters */
#define APP_GFX_BACKEND_NAME "gfx_GPU"
#define APP_GFX_BACKEND_INFER_NAME "gfx_GPU"

/* pipeline tasks parameters */
#define APP_RC_CYCLE_MIN 200
#define APP_RC_CYCLE_INC 10

/* other parameters */
/* rotation is needed to display in landscape because display RK055 is portrait */
#define APP_DISPLAY_LANDSCAPE_ROTATE          ROTATE_90

/* select inference model converted for NPU */
#define APP_USE_NEUTRON64_MODEL

/* The size of Tensor Arena buffer for TensorFlowLite-Micro */
#ifdef APP_USE_NEUTRON64_MODEL
#define HAL_TFLM_TENSOR_ARENA_SIZE_KB         1200
#else
#define HAL_TFLM_TENSOR_ARENA_SIZE_KB         1300
#endif

/* Tensorflow lite Model data */
#ifdef APP_USE_NEUTRON64_MODEL
#define APP_TFLITE_HAND_LANDMARK_DATA       "hand_landmark_quant_int8_npu64_tflite.h"
#else
#define APP_TFLITE_HAND_LANDMARK_DATA       "hand_landmark_quant_int8_tflite.h"
#endif
#define APP_TFLITE_GESTURE_EMBEDDER_DATA    "gesture_embedder1_i8_opt_tflite.h"
#define APP_TFLITE_GESTURE_CLASSIFIER_DATA  "canned_gesture_classifier_i8_opt_tflite.h"

/* Tensorflow lite Model info */
#define APP_TFLITE_HAND_LANDMARK_INFO       "hand_landmark_quant_int8_tflite_info.h"
#define APP_TFLITE_GESTURE_EMBEDDER_INFO    "gesture_embedder1_i8_opt_tflite_info.h"
#define APP_TFLITE_GESTURE_CLASSIFIER_INFO  "canned_gesture_classifier_i8_opt_tflite_info.h"

#include APP_TFLITE_HAND_LANDMARK_INFO
#include APP_TFLITE_GESTURE_EMBEDDER_INFO
#include APP_TFLITE_GESTURE_CLASSIFIER_INFO

#define MODEL_NUM_3D_LANDMARKS HAND_LANDMARK_NUM_LANDMARKS

#define HANDLANDMARK_MODEL_ID       1
#define GESTURE_EMBEDDER_MODEL_ID   2
#define GESTURE_CLASSIFIER_MODEL_ID 3

#endif /* _MPP_CONFIG_H */
