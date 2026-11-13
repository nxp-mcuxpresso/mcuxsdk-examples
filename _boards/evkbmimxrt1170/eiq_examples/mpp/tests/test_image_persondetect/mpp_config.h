/*
 * Copyright 2024, 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _MPP_CONFIG_H
#define _MPP_CONFIG_H

#include "test_config.h"

/* This header configures the MPP HAL and the application according to the board model */

/*******************************************************************************
 * HAL configuration (Mandatory)
 ******************************************************************************/
/* Set here all the static configuration of the Media Processing Pipeline HAL */

/**
 * This is the evkbmimxrt1170 board configuration
 * Disabling HAL of unused/missing devices saves memory
 */
#define HAL_ENABLE_2D_IMGPROC
#define HAL_ENABLE_GFX_DEV_Pxp 1
#define HAL_ENABLE_GFX_DEV_Cpu 0
#define HAL_ENABLE_GFX_DEV_GPU 0
/**
 * This is the inference HAL configuration
 */

/* This example uses TFlite inference engine */
#define HAL_ENABLE_INFERENCE_TFLITE 1

/* The size of Tensor Arena buffer for TensorFlowLite-Micro */
/* minimum required arena size for persondetect */
#ifndef USE_NAS_OPTIMIZED_MODEL
#define HAL_TFLM_TENSOR_ARENA_SIZE_KB             202
#else
#define HAL_TFLM_TENSOR_ARENA_SIZE_KB             630
#endif


/**
 * This is the PXP HAL configuration
 */

/* Workaround for the PXP bug where BGR888 is output instead of RGB888 [MPP-97] */
#define HAL_PXP_WORKAROUND_OUT_RGB            1

/**
 * This is the display HAL configuration
 */

/* The display max byte per pixel */
#define HAL_DISPLAY_MAX_BPP                   2

/**
 * This is HAL debug configuration
 */

/*
 * Log level configuration
 * ERR:   0
 * INFO:  1
 * DEBUG: 2
 * FULL:  3 (all logs with func:line)
 * Kconfig FORCE_HAL_LOG_LEVEL, when enabled, takes precedence over this
 * value and over -DHAL_LOG_LEVEL (build_mpp.py -d).
 */
#ifndef HAL_LOG_LEVEL
#define HAL_LOG_LEVEL 0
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
/* define a Tensorflow lite model data input */
#ifndef USE_NAS_OPTIMIZED_MODEL
#define APP_TFLITE_PERSONDETECT_DATA "models/persondetect/persondetect_160_128_tflite.h"
#define APP_TFLITE_PERSONDETECT_INFO "models/persondetect/persondetect_160_128_tflite_info.h"
/* define a static image that will be included if needed */
#define APP_STATIC_IMAGE_NAME "images/skigirl_COCO_160_128_rgb.h"
#else
#define APP_TFLITE_PERSONDETECT_DATA "models/persondetect/persondetect_220_220_tflite.h"
#define APP_TFLITE_PERSONDETECT_INFO "models/persondetect/persondetect_220_220_tflite_info.h"
/* define a static image that will be included if needed */
#define APP_STATIC_IMAGE_NAME "images/couple_COCO_220_220_rgb.h"
#endif

/* detection boxes params */
/* maximum number of boxes stored in RAM by APP (1box ~= 16B) */
#define APP_MAX_BOXES 10000

#endif /* _MPP_CONFIG_H */
