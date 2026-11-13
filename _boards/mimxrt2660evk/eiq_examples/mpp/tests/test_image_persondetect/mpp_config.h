/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _MPP_CONFIG_H
#define _MPP_CONFIG_H

#include "test_config.h"

/* This header configures the MPP HAL and the application for the mimxrt2660evk board */

/*******************************************************************************
 * HAL configuration (Mandatory)
 ******************************************************************************/

#define HAL_ENABLE_DISPLAY
#define HAL_ENABLE_DISPLAY_DEV_DcifRk055        0
#define HAL_ENABLE_2D_IMGPROC
#define HAL_ENABLE_GFX_DEV_Pxp                  0
#define HAL_ENABLE_GFX_DEV_Cpu                  1
#define HAL_ENABLE_GFX_DEV_FlexGPU            0

/* Camera: disabled for static image test. */
#define HAL_ENABLE_CAMERA                       0

/* Inference: use TFLite-Micro with the Neutron NPU backend (npu256). */
#define HAL_ENABLE_INFERENCE_TFLITE             1

/* minimum required arena size for persondetect converted for NPU */
#define HAL_TFLM_TENSOR_ARENA_SIZE_KB           550

/*
 * Enable this flag to define TFlite tensor arena non-cacheable.
 * Allocating tensor arena in non-cacheable memory may improve performance of
 * operators executed on NPU, but decreases performance on CPU.
 */
#define HAL_TENSOR_ARENA_NCACHE                 1

/* Log level configuration
 * ERR:   0
 * INFO:  1
 * DEBUG: 2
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

/* select inference model converted for NPU (npu256) */
#define APP_USE_NEUTRON256_MODEL

/* Tensorflow lite Model data */
#define APP_TFLITE_PERSONDETECT_DATA "persondetect_160_128_npu256_tflite.h"
#define APP_TFLITE_PERSONDETECT_INFO "persondetect_160_128_tflite_info.h"

/* define a static image that will be included if needed */
#define APP_STATIC_IMAGE_NAME "skigirl_COCO_160_128_rgb.h"

/* detection boxes params */
/* maximum number of boxes stored in RAM by APP (1box ~= 16B) */
#define APP_MAX_BOXES 100

#endif /* _MPP_CONFIG_H */
