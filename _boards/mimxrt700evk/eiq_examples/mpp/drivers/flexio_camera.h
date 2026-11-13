/*
 * Copyright 2024-2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "camera_config.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/

/*******************************************************************************
 * Variables
 ******************************************************************************/
extern volatile CameraDvpTransfer g_dvpTransfer;
extern volatile uint32_t g_newVideoFrame;
extern volatile CameraBuffer_t *g_stCamBuf;
/* true while the EZH-V has a buffer assigned (is waiting for VSYNC or writing it) */
extern volatile bool g_ezhvArmed;

/* Debug: set to 1 to enable camera buffer handover diagnostics */
#ifndef EZHV_CAM_DEBUG
#define EZHV_CAM_DEBUG 0
#endif

#if EZHV_CAM_DEBUG
/* Number of frames completed by EZH-V (incremented in EZHV_Callback) */
extern volatile uint32_t g_ezhvFrameCnt;
/* Buffer index completed by the most recent EZHV_Callback */
extern volatile uint32_t g_ezhvLastDoneIdx;
/* Number of times the EZH-V was parked because no free buffer was available */
extern volatile uint32_t g_ezhvParkCnt;
/* Number of buffers released through the HAL enqueue */
extern volatile uint32_t g_ezhvReleaseCnt;
/* Number of dequeues refused because the previous frame was not released yet */
extern volatile uint32_t g_ezhvBusyCnt;
#endif

/*******************************************************************************
 * API
 ******************************************************************************/

#if defined(__cplusplus)
extern "C" {
#endif /*_cplusplus*/

/* Hook type called from the EZH-V ISR each time a frame is completed */
typedef void (*camera_dvp_frame_notify_t)(void);

void CAMERA_Init(void);
/* Register a hook called from ISR context when a frame is completed (NULL to disable). */
void CAMERA_DvpSetFrameNotify(camera_dvp_frame_notify_t notify);
/* Reset handover state and arm the EZH-V. g_stCamBuf must be set before calling. */
void CAMERA_DvpStartCapture(void);
/* Return the latest completed frame, or NULL if none is available.
 * release_prev: true when the HAL enqueue is not used, the previously delivered
 * buffer is then considered consumed. When false, a new frame is only handed out
 * after CAMERA_DvpReleaseFrame() released the previous one. */
void *CAMERA_DvpGetFrame(bool release_prev);
/* Give the buffer held by the pipeline back to the EZH-V (called from HAL enqueue). */
void CAMERA_DvpReleaseFrame(void);
/*! @} */

#if defined(__cplusplus)
}
#endif /*_cplusplus*/
