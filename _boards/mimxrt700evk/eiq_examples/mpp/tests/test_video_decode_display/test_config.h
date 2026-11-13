/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _TEST_CONFIG_H
#define _TEST_CONFIG_H

/*
 * This is the test configuration for evkbmimxrt1170
 */

/*******************************************************************************
 * TEST configuration
 ******************************************************************************/

 /* File source configuration */
#define FILE_PATH "/000.mjp"
#define FILE_TYPE MPP_FILE_MJPEG
#define FILE_LOOP true

/* Decoded JPEG video parameters */
#define DECODED_VIDEO_FORMAT MPP_PIXEL_JPEG
#define DECODED_VIDEO_HEIGHT 480
#define DECODED_VIDEO_WIDTH 640

/* pick HW JPEG DEC for image decoding by default */
#ifndef IMG_DECODE_DEV_NAME
#define IMG_DECODE_DEV_NAME "jpeg_HW"
#endif

#endif /* _TEST_CONFIG_H */
