/*
 * Copyright 2026 NXP.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*
 * @brief camera configuration for RT2660 ISI + OV5640 MIPI CSI-2.
 *
 * Defines the camera device/receiver handles used by hal/hal_camera_isi_ov5640.c.
 * Mirrors the SDK examples/_boards/mimxrt2660evk/isi_board.c.
 */

#include "fsl_camera.h"
#include "fsl_camera_receiver.h"
#include "fsl_camera_device.h"
#include "fsl_isi_camera_adapter.h"
#include "fsl_ov5640.h"
#include "board.h"
#if defined(BOARD_USE_PCAL6524) && BOARD_USE_PCAL6524
#include "fsl_pcal6524.h"
#endif

/* ISI input port fed by the MIPI CSI-2 -> REFORMATTER pixel link */
#define CAMERA_ISI_INPUT_PORT 2U

static isi_private_data_t s_isiPrivateData;

static isi_resource_t s_isiResource = {
    .isiBase      = (ISI_Type *)MEDIA__ISI_BASE,
    .isiInputPort = CAMERA_ISI_INPUT_PORT,
};

/* ISI camera receiver handle */
camera_receiver_handle_t cameraReceiver = {
    .resource    = &s_isiResource,
    .ops         = &isi_ops,
    .privateData = &s_isiPrivateData,
};

#if defined(BOARD_USE_PCAL6524) && BOARD_USE_PCAL6524
/* OV5640 reset (CSI_RST_B) and power control (CSI_PWR_CTL) go through the PCAL6524 expander */
static void BOARD_PullCameraResetPin(bool pullUp)
{
    pcal6524_handle_t *h = BOARD_GetPCAL6524Handle();
    if (pullUp)
    {
        (void)PCAL6524_SetPins(h, 1UL << BOARD_PCAL6524_CSI_RST_B);
    }
    else
    {
        (void)PCAL6524_ClearPins(h, 1UL << BOARD_PCAL6524_CSI_RST_B);
    }
}

static void BOARD_PullCameraPowerDownPin(bool pullUp)
{
    pcal6524_handle_t *h = BOARD_GetPCAL6524Handle();
    if (pullUp)
    {
        (void)PCAL6524_SetPins(h, 1UL << BOARD_PCAL6524_CSI_PWR_CTL);
    }
    else
    {
        (void)PCAL6524_ClearPins(h, 1UL << BOARD_PCAL6524_CSI_PWR_CTL);
    }
}
#else
/* No PCAL6524 expander support in this build: camera reset/power pins cannot be driven. */
static void BOARD_PullCameraResetPin(bool pullUp)
{
    (void)pullUp;
}

static void BOARD_PullCameraPowerDownPin(bool pullUp)
{
    (void)pullUp;
}
#endif

static ov5640_resource_t s_ov5640Resource = {
    .i2cSendFunc      = BOARD_Camera_I2C_SendSCCB,
    .i2cReceiveFunc   = BOARD_Camera_I2C_ReceiveSCCB,
    .pullResetPin     = BOARD_PullCameraResetPin,
    .pullPowerDownPin = BOARD_PullCameraPowerDownPin,
};

/* OV5640 camera device handle */
camera_device_handle_t cameraDevice = {
    .resource = &s_ov5640Resource,
    .ops      = &ov5640_ops,
};

/* Overrides the weak MEDIA__ISI_IRQHandler of the startup file and forwards to the
 * ISI camera adapter (the vector table is in flash, so NVIC_SetVector() cannot be used). */
void MEDIA__ISI_IRQHandler(void)
{
    ISI_ADAPTER_IRQHandler(&cameraReceiver);
    __DSB();
}

