/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _TEST_CONFIG_H
#define _TEST_CONFIG_H

#include <stdbool.h>

/*
 * This is the test configuration for mimxrt700evk
 */

/*******************************************************************************
 * TEST configuration
 ******************************************************************************/

#ifndef APP_CONFIG
#define APP_CONFIG  0
#endif

#define EXPECTED_IRIS_LANDMARK_MAX_INF_TIME     10U  /* ms */

#if (APP_CONFIG==0) /* default app config */
#include "internal/images/test_ir_eye4_64_64_rgb.h"
#define SRC_IMAGE_FORMAT SRC_IMAGE_TEST_IR_EYE4_64_64_RGB_FORMAT
#define SRC_IMAGE_CHANNELS_NUMBER SRC_IMAGE_TEST_IR_EYE4_64_64_RGB_CHANNELS_NUMBER
#define SRC_IMAGE_HEIGHT SRC_IMAGE_TEST_IR_EYE4_64_64_RGB_HEIGHT
#define SRC_IMAGE_WIDTH SRC_IMAGE_TEST_IR_EYE4_64_64_RGB_WIDTH 
void *image_data = (void *)test_ir_eye4_64_64_rgb_data;
#elif (APP_CONFIG==1)
#include "internal/images/test_eye_photo_64_64_rgb.h"
#define SRC_IMAGE_FORMAT SRC_IMAGE_TEST_EYE_PHOTO_64_64_RGB_FORMAT
#define SRC_IMAGE_CHANNELS_NUMBER SRC_IMAGE_TEST_EYE_PHOTO_64_64_RGB_CHANNELS_NUMBER
#define SRC_IMAGE_HEIGHT SRC_IMAGE_TEST_EYE_PHOTO_64_64_RGB_HEIGHT 
#define SRC_IMAGE_WIDTH  SRC_IMAGE_TEST_EYE_PHOTO_64_64_RGB_WIDTH
void *image_data = (void *)test_eye_photo_64_64_rgb_data;
#elif (APP_CONFIG==2)
#include "internal/images/test_eye_camera_ir_up_64_64_rgb.h"
#define SRC_IMAGE_FORMAT SRC_IMAGE_TEST_EYE_CAMERA_IR_UP_64_64_RGB_FORMAT
#define SRC_IMAGE_CHANNELS_NUMBER SRC_IMAGE_TEST_EYE_CAMERA_IR_UP_64_64_RGB_CHANNELS_NUMBER
#define SRC_IMAGE_HEIGHT SRC_IMAGE_TEST_EYE_CAMERA_IR_UP_64_64_RGB_HEIGHT 
#define SRC_IMAGE_WIDTH  SRC_IMAGE_TEST_EYE_CAMERA_IR_UP_64_64_RGB_WIDTH
void *image_data = (void *)test_eye_camera_ir_up_64_64_rgb_data;
#elif (APP_CONFIG==3)
#include "internal/images/test_eye_camera_ir_side_right_64_64_rgb.h"
#define SRC_IMAGE_FORMAT SRC_IMAGE_TEST_EYE_CAMERA_IR_SIDE_RIGHT_64_64_RGB_FORMAT
#define SRC_IMAGE_CHANNELS_NUMBER SRC_IMAGE_TEST_EYE_CAMERA_IR_SIDE_RIGHT_64_64_RGB_CHANNELS_NUMBER
#define SRC_IMAGE_HEIGHT SRC_IMAGE_TEST_EYE_CAMERA_IR_SIDE_RIGHT_64_64_RGB_HEIGHT 
#define SRC_IMAGE_WIDTH  SRC_IMAGE_TEST_EYE_CAMERA_IR_SIDE_RIGHT_64_64_RGB_WIDTH
void *image_data = (void *)test_eye_camera_ir_side_right_64_64_rgb_data;
#elif (APP_CONFIG==4)
#include "internal/images/test_eye_camera_ir_side_left_64_64_rgb.h"
#define SRC_IMAGE_FORMAT SRC_IMAGE_TEST_EYE_CAMERA_IR_SIDE_LEFT_64_64_RGB_FORMAT
#define SRC_IMAGE_CHANNELS_NUMBER SRC_IMAGE_TEST_EYE_CAMERA_IR_SIDE_LEFT_64_64_RGB_CHANNELS_NUMBER
#define SRC_IMAGE_HEIGHT SRC_IMAGE_TEST_EYE_CAMERA_IR_SIDE_LEFT_64_64_RGB_HEIGHT 
#define SRC_IMAGE_WIDTH  SRC_IMAGE_TEST_EYE_CAMERA_IR_SIDE_LEFT_64_64_RGB_WIDTH
void *image_data = (void *)test_eye_camera_ir_side_left_64_64_rgb_data;
#else
#pragma message "configuration APP_CONFIG value is not supported by test"
#endif

#endif /* _TEST_CONFIG_H */
