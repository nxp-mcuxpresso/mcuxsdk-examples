/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _TEST_CONFIG_H
#define _TEST_CONFIG_H

/*
 * This is the test configuration for mimxrt2660evk
 */

#ifndef APP_CONFIG
#define APP_CONFIG 0
#endif

#if (APP_CONFIG==0) /* default app config */
#include "images/skigirl_COCO_160_128_rgb.h"
#define SRC_IMAGE_FORMAT SRC_IMAGE_SKIGIRL_COCO_160_128_RGB_FORMAT
#define SRC_IMAGE_CHANNELS_NUMBER SRC_IMAGE_SKIGIRL_COCO_160_128_RGB_CHANNELS_NUMBER
#define SRC_IMAGE_HEIGHT SRC_IMAGE_SKIGIRL_COCO_160_128_RGB_HEIGHT
#define SRC_IMAGE_WIDTH SRC_IMAGE_SKIGIRL_COCO_160_128_RGB_WIDTH
void *image_data = (void *)skigirl_COCO_160_128_rgb_data;
#define IMAGE_NAME "skigirl_COCO_160_128_rgb"
/* Software PISANO checksum (see mpp_config.h) */
#define CHECKSUM_TYPE_EXPECTED_PISANO   1
#define EXPECTED_CHECKSUM 0x137c012a

#else
#pragma message "configuration APP_CONFIG value is not supported by test"
#endif

#endif /* _TEST_CONFIG_H */
