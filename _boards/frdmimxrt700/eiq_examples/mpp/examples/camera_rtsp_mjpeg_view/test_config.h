/*
 * Copyright 2025-2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _TEST_CONFIG_H
#define _TEST_CONFIG_H

/*
 * This is the configuration for frdmimxrt700 - camera_rtsp_mjpeg_view
 * RTSP/RTP MJPEG source -> JPEG HW decode -> convert -> display
 */

/*******************************************************************************
 * RTSP source configuration
 ******************************************************************************/

/* WiFi credentials */
#define APP_WIFI_SSID  "VTEC_WIFI_5G"
#define APP_WIFI_PSK   "VTEC_w1r3l355"

/* RTSP server port */
#define RTSP_SERVER_PORT    8554

/* RTSP server IP address (Linux PC running MediaMTX) */
#define configGW_ADDR0      100
#define configGW_ADDR1      100
#define configGW_ADDR2      101
#define configGW_ADDR3      101

/* RTSP stream path */
#define RTSP_STREAM_PATH    "photo"

/* Source image dimensions (must match the stream resolution). */
#define SRC_IMAGE_WIDTH     1280
#define SRC_IMAGE_HEIGHT    720

/* RTSP receive buffer size */
#define RTSP_BUF_SIZE       (600 * 1024)

#endif /* _TEST_CONFIG_H */
