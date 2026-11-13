/*
 * Copyright 2024-2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/* FreeRTOS kernel includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "mpp_config.h"

#if defined(HAL_ENABLE_CAMERA_DEV_EzhV_Ov7670) && (HAL_ENABLE_CAMERA_DEV_EzhV_Ov7670 == 1)
#include "flexio_camera.h"
#include "fsl_debug_console.h"
#include "pin_mux.h"
#include "clock_config.h"
#include "board.h"
#include "fsl_gpio.h"
#include "camera_config.h"
#include "fsl_ov7670.h"
#include "fsl_inputmux.h"
#include "fsl_ezhv.h"
#include "ezhv_para.h"
#include "ezhv_support.h"
#include "fsl_flexio_camera.h"
#if defined(SDK_I2C_BASED_COMPONENT_USED) && SDK_I2C_BASED_COMPONENT_USED
#include "fsl_lpi2c.h"
#endif /* SDK_I2C_BASED_COMPONENT_USED */

/*******************************************************************************
 * Definitions
 ******************************************************************************/
#define VSYNC_IRQ_HANDLER GPIO20_IRQHandler
#define SCCB_CLOCK_FREQ    CLOCK_GetLPFlexCommClkFreq(8U)
#define SCCB_BASE          ((LPI2C_Type *)LPI2C8_BASE)
#define DEMO_FLEXIO_CLOCK_FREQ CLOCK_GetFlexioClkFreq()
#define FLEXIO_MAX_FREQ (DEMO_FLEXIO_CLOCK_FREQ / 2U)
#define FLEXIO_MIN_FREQ (DEMO_FLEXIO_CLOCK_FREQ / 512U)
/*******************************************************************************
 * Prototypes
 ******************************************************************************/
static void CAMERA_I2CInit(void);
static status_t CAMERA_I2CSend(uint8_t deviceAddress,
                         uint32_t subAddress,
                         uint8_t subAddressSize,
                         const uint8_t *txBuff,
                         uint8_t txBuffSize);
static status_t CAMERA_I2CReceive(uint8_t deviceAddress,
                            uint32_t subAddress,
                            uint8_t subAddressSize,
                            uint8_t *rxBuff,
                            uint8_t rxBuffSize);
static void CAMERA_XclkInit(uint32_t freq_Hz);
static void CAMERA_FlexioInit(void);
static void CAMERA_InterruptsInit(void);
static void CAMERA_ResetPinInit(void);
/*******************************************************************************
 * Variables
 *******************************************************************************/
/* variable of transfer handle. */
static lpi2c_master_handle_t s_handle;
/* flag of I2C transfer completion. */
static volatile bool g_MasterCompletionFlag = false;
/* flag of I2C transfer with no ack. */
static volatile bool g_MasterNackFlag       = false;
/* camera buffers */
uint8_t s_buf[CAMERA_HEIGHT*CAMERA_STRIDE] __attribute__((section(".ezhv_camera"))) __attribute__((aligned(128)));
uint8_t s_buf1[CAMERA_HEIGHT*CAMERA_STRIDE] __attribute__((section(".ezhv_camera"))) __attribute__((aligned(128)));

volatile uint32_t g_newVideoFrame = 0;

volatile CameraDvpTransfer g_dvpTransfer = {
  .driverIdx = 0,
  .userIdx = 1,
  .queue[0] = {
    .len = CAMERA_HEIGHT * CAMERA_STRIDE,
    .pBuf = NULL,
  },
  .queue[1] = {
    .len = CAMERA_HEIGHT* CAMERA_STRIDE,
    .pBuf = NULL,
  },
};

volatile CameraBuffer_t *g_stCamBuf = NULL;

/*
 * Buffer ownership tracking (CPU side only, the EZH-V image is unchanged).
 * - g_dvpTransfer.driverIdx: buffer the EZH-V is armed with, valid when g_ezhvArmed is true
 * - s_readyIdx: latest completed frame not yet delivered to the pipeline (-1 if none)
 * - s_heldIdx: buffer currently owned by the pipeline (-1 if none)
 * The EZH-V is never armed with the held buffer. When no free buffer is available
 * the EZH-V is parked (pBuf = NULL), so it drops frames instead of overwriting.
 */
static volatile int32_t s_readyIdx = -1;
static volatile int32_t s_heldIdx  = -1;
volatile bool g_ezhvArmed = false;
/* Optional hook called from the EZH-V ISR when a frame is completed */
static camera_dvp_frame_notify_t s_frameNotify = NULL;

#if EZHV_CAM_DEBUG
volatile uint32_t g_ezhvFrameCnt = 0;
volatile uint32_t g_ezhvLastDoneIdx = 0;
volatile uint32_t g_ezhvParkCnt = 0;
volatile uint32_t g_ezhvReleaseCnt = 0;
volatile uint32_t g_ezhvBusyCnt = 0;
#endif

static ov7670_resource_t ov7670Resource = {
    .i2cSendFunc    = CAMERA_I2CSend,
    .i2cReceiveFunc = CAMERA_I2CReceive,
    .xclock         = kOV7670_InputClock12MHZ,
};

camera_device_handle_t cameraDevice = {
    .resource = &ov7670Resource,
    .ops      = &ov7670_ops,
};

/*******************************************************************************
 * Code
 ******************************************************************************/
/*!
 * @brief Main function
 */
void CAMERA_Init(void)
{
    const camera_config_t cameraConfig = {
        .pixelFormat = kVIDEO_PixelFormatRGB565,
	    .bytesPerPixel = CAMERA_BPP,
	    .resolution = FSL_VIDEO_RESOLUTION(CAMERA_WIDTH,CAMERA_HEIGHT),
	    .interface = kCAMERA_InterfaceGatedClock,
	    .controlFlags = CAMERA_CTRL_FLAG,
	    .framePerSec = CAMERA_FRAME_RATE
    };

    g_dvpTransfer.queue[0].pBuf = (void *)s_buf;
    g_dvpTransfer.queue[1].pBuf = (void *)s_buf1;

    /* make sure flexio root clock freq >= 4 * XCLK freq */
    CLOCK_AttachClk(kMAIN_PLL_PFD3_to_FLEXIO);
    CLOCK_SetClkDiv(kCLOCK_DivFlexioClk, 6U);
    RESET_PeripheralReset(kFLEXIO0_RST_SHIFT_RSTn);

    CAMERA_ResetPinInit();
    /* Init the I2C to configure ov7670 */
    CAMERA_I2CInit();
    /* Init Flexio to receive data from ov7670 */
    CAMERA_FlexioInit();
    /* Init Interrupts */
    CAMERA_InterruptsInit();
    /* Configure the camera sensor OV7670 */
    status_t ov7670_status = kStatus_Success;
    do
    {
       ov7670_status = CAMERA_DEVICE_Init(&cameraDevice, &cameraConfig);
    } while(ov7670_status != kStatus_Success);

    return;
}

/*!
 * brief callback function for lpi2c.
 *
 */
static void lpi2c_camera_callback(LPI2C_Type *base,
                     lpi2c_master_handle_t *handle,
                                   status_t status,
                                    void *userData)
{
    if (status == kStatus_LPI2C_Nak)
    {
        g_MasterNackFlag = true;
    }
    else
    {
        g_MasterCompletionFlag = true;
        /* Display failure information when status is not success. */
        if (status != kStatus_Success)
        {
            //PRINTF("Error occured during transfer!");
        }
    }
}

/*!
 * brief Initialize Camera SCCB interface.
 *
 */
static void CAMERA_I2CInit(void)
{
    /* i2c master init */
    lpi2c_master_config_t masterConfig;

    CLOCK_AttachClk(kOSC_CLK_to_FCCLK0);
    CLOCK_AttachClk(kFCCLK0_to_FLEXCOMM8);

    /* Create the LPI2C handle for the non-blocking transfer */
    LPI2C_MasterTransferCreateHandle(SCCB_BASE, &s_handle,
                                lpi2c_camera_callback, NULL);

    /*
     * masterConfig.debugEnable = false;
     * masterConfig.ignoreAck = false;
     * masterConfig.pinConfig = kLPI2C_2PinOpenDrain;
     * masterConfig.baudRate_Hz = 100000U;
     * masterConfig.busIdleTimeout_ns = 0;
     * masterConfig.pinLowTimeout_ns = 0;
     * masterConfig.sdaGlitchFilterWidth_ns = 0;
     * masterConfig.sclGlitchFilterWidth_ns = 0;
     */
    LPI2C_MasterGetDefaultConfig(&masterConfig);
    /* Initialize the LPI2C master peripheral */
    LPI2C_MasterInit(SCCB_BASE, &masterConfig, SCCB_CLOCK_FREQ);
}

/*!
 * brief Camera SCCB Send.
 *
 */
static status_t CAMERA_I2CSend(uint8_t deviceAddress,
                         uint32_t subAddress,
                         uint8_t subAddressSize,
                         const uint8_t *txBuff,
                         uint8_t txBuffSize)
{
    status_t reVal = kStatus_Success;
    lpi2c_master_transfer_t masterXfer;
	memset(&masterXfer, 0, sizeof(masterXfer));

    /* Prepare transfer structure. */
    masterXfer.slaveAddress   = deviceAddress;
    masterXfer.direction      = kLPI2C_Write;
    masterXfer.subaddress     = subAddress;
    masterXfer.subaddressSize = subAddressSize;
    masterXfer.data           = (void *)txBuff;
    masterXfer.dataSize       = txBuffSize;
    masterXfer.flags          = kLPI2C_TransferDefaultFlag;

    reVal = LPI2C_MasterTransferNonBlocking(SCCB_BASE, &s_handle, &masterXfer);
    if (reVal != kStatus_Success)
    {
        return -1;
    }
	
    /*  wait for transfer completed. */
    while ((!g_MasterNackFlag) && (!g_MasterCompletionFlag))
    {
    }

    g_MasterNackFlag = false;

    if (g_MasterCompletionFlag == true)
    {
        g_MasterCompletionFlag = false;
        return kStatus_Success;
    }
    else
    {
        return kStatus_Fail;
    }

}

/*!
 * brief Camera SCCB Receive.
 *
 */
static status_t CAMERA_I2CReceive(uint8_t deviceAddress,
                            uint32_t subAddress,
                            uint8_t subAddressSize,
                            uint8_t *rxBuff,
                            uint8_t rxBuffSize)
{
    status_t reVal = kStatus_Success;
    lpi2c_master_transfer_t masterXfer;
	memset(&masterXfer, 0, sizeof(masterXfer));
    /* Prepare transfer structure. */
    masterXfer.slaveAddress   = deviceAddress;
    masterXfer.subaddress     = subAddress;
    masterXfer.subaddressSize = 1;
    masterXfer.data           = NULL;
    masterXfer.dataSize       = 0;
    masterXfer.direction      = kLPI2C_Write;
    masterXfer.flags          = kLPI2C_TransferDefaultFlag;

    reVal = LPI2C_MasterTransferNonBlocking(SCCB_BASE, &s_handle, &masterXfer);
    if (reVal != kStatus_Success)
    {
        return -1;
    }
    /*  wait for transfer completed. */
    while ((!g_MasterNackFlag) && (!g_MasterCompletionFlag))
    {
    }

    g_MasterNackFlag = false;
    if (g_MasterCompletionFlag == true)
    {
        g_MasterCompletionFlag = false;
    }
    else
    {
        return kStatus_Fail;
    }

    /* Prepare transfer structure. */
    masterXfer.slaveAddress   = deviceAddress;
    masterXfer.subaddress     = 0x0;
    masterXfer.subaddressSize = 0;
    masterXfer.data           = rxBuff;
    masterXfer.dataSize       = rxBuffSize;
    masterXfer.direction      = kLPI2C_Read;
    masterXfer.flags          = kLPI2C_TransferDefaultFlag;

    reVal = LPI2C_MasterTransferNonBlocking(SCCB_BASE, &s_handle, &masterXfer);
    if (reVal != kStatus_Success)
    {
        return -1;
    }
    /*  wait for transfer completed. */
    while ((!g_MasterNackFlag) && (!g_MasterCompletionFlag))
    {
    }

    g_MasterNackFlag = false;
    if (g_MasterCompletionFlag == true)
    {
        g_MasterCompletionFlag = false;
        return kStatus_Success;
    }
    else
    {
        return kStatus_Fail;
    }
}

static void CAMERA_ResetPinInit(void)
{
    gpio_pin_config_t outConfig = {kGPIO_DigitalOutput, 1};

    GPIO_PinInit(DEMO_RESET_PORT, DEMO_RESET_PIN, &outConfig);
}

/*!
 * brief Initialize flexio for cameraIf.
 *
 */
static void CAMERA_FlexioInit(void)
{
    /* Initialize */
    FLEXIO_CAMERA_Type base = {
		.flexioBase = FLEXIO,
		.timerIdx = DEMO_FLEXIO_PCLK_TIMER,
		.datPinStartIdx = DEMO_FLEXIO_DATA0_IDX,
		.hrefPinIdx =DEMO_FLEXIO_HREF_IDX,
		.pclkPinIdx = DEMO_FLEXIO_PCLK_IDX,
		.shifterStartIdx = DEMO_FLEXIO_SHIFTER0_IDX,
		.shifterCount = DEMO_FLEXIO_SHIFTER_NUM,
    };

    flexio_camera_config_t config;
    FLEXIO_CAMERA_GetDefaultConfig(&config);
    config.enablecamera = true;
    config.enableInDebug = true;
    FLEXIO_CAMERA_Init(&base, &config);
    CAMERA_XclkInit(DEMO_FLEXIO_XCLK_FREQ_HZ);

    /* flexio's shifter0 interrupt is used by the EZH-V. */
    FLEXIO_CAMERA_EnableInterrupt(&base);
}

/*!
 * brief Configure the XCLK frequency.
 *
 */
static void CAMERA_XclkInit(uint32_t freq_Hz)
{
    assert((freq_Hz < FLEXIO_MAX_FREQ) && (freq_Hz > FLEXIO_MIN_FREQ));

    uint32_t lowerValue = 0;
    uint32_t upperValue = 0;
    uint32_t sum        = 0;
    flexio_timer_config_t timerConfig;

    /* Configure the timer DEMO_FLEXIO_TIMER_CH for generating PWM */
    timerConfig.triggerSelect   = 0U; /* any value, ok */
    timerConfig.triggerSource   = kFLEXIO_TimerTriggerSourceInternal;
    timerConfig.triggerPolarity = kFLEXIO_TimerTriggerPolarityActiveLow;
    timerConfig.pinConfig       = kFLEXIO_PinConfigOutput;
    timerConfig.pinPolarity     = kFLEXIO_PinActiveHigh;
    timerConfig.pinSelect       = DEMO_FLEXIO_XCLK_IDX; /* Set pwm output */
    timerConfig.timerMode       = kFLEXIO_TimerModeDual8BitPWM;
    timerConfig.timerOutput     = kFLEXIO_TimerOutputOneNotAffectedByReset;
    timerConfig.timerDecrement  = kFLEXIO_TimerDecSrcOnFlexIOClockShiftTimerOutput;
    timerConfig.timerDisable    = kFLEXIO_TimerDisableNever;
    timerConfig.timerEnable     = kFLEXIO_TimerEnabledAlways;
    timerConfig.timerReset      = kFLEXIO_TimerResetNever;
    timerConfig.timerStart      = kFLEXIO_TimerStartBitDisabled;
    timerConfig.timerStop       = kFLEXIO_TimerStopBitDisabled;

    /* Calculate timer lower and upper values of TIMCMP */
    /* Calculate the nearest integer value for sum, 
       using formula round(x) = (2 * floor(x) + 1) / 2 */
    /* sum = DEMO_FLEXIO_CLOCK_FREQ / freq_H */
    sum = (DEMO_FLEXIO_CLOCK_FREQ * 2 / freq_Hz + 1) / 2;

    /* Calculate the nearest integer value for lowerValue,
       the high period of the pwm output */
    lowerValue = (sum >> 1) - 1;
    /* Calculate upper value, the low period of the pwm output */
    upperValue = (sum >> 1) - 1;

    timerConfig.timerCompare = ((upperValue << 8U) | (lowerValue));

    FLEXIO_SetTimerConfig(FLEXIO, DEMO_FLEXIO_XCLK_TIMER, &timerConfig);
}

/* Arm the EZH-V with buffer idx. The EZH-V samples pBuf/len only at VSYNC while idle. */
static void CAMERA_DvpArm(uint32_t idx)
{
    g_dvpTransfer.driverIdx = idx;
    g_stCamBuf->len  = g_dvpTransfer.queue[idx].len;
    g_stCamBuf->pBuf = g_dvpTransfer.queue[idx].pBuf;
    g_ezhvArmed = true;
}

/* Find a buffer that is not held by the pipeline, not the undelivered ready frame
 * and not equal to 'exclude'. Returns -1 if none. */
static int32_t CAMERA_DvpFindFree(int32_t exclude)
{
    for (uint32_t k = 1; k <= QUEUE_SIZE; k++)
    {
        int32_t idx = (int32_t)((g_dvpTransfer.driverIdx + k) % QUEUE_SIZE);
        if ((idx != s_heldIdx) && (idx != s_readyIdx) && (idx != exclude))
        {
            return idx;
        }
    }
    return -1;
}

void CAMERA_DvpSetFrameNotify(camera_dvp_frame_notify_t notify)
{
    s_frameNotify = notify;
}

void CAMERA_DvpStartCapture(void)
{
    s_readyIdx = -1;
    s_heldIdx  = -1;
    g_newVideoFrame = 0;
    CAMERA_DvpArm(g_dvpTransfer.driverIdx);
}

/* Re-arm a parked EZH-V if a free buffer is available. Call with EZHV_IRQn disabled. */
static void CAMERA_DvpRearmIfParked(void)
{
    if (!g_ezhvArmed)
    {
        int32_t idx = CAMERA_DvpFindFree(-1);
        if (idx >= 0)
        {
            CAMERA_DvpArm((uint32_t)idx);
        }
    }
}

void CAMERA_DvpReleaseFrame(void)
{
    DisableIRQ(EZHV_IRQn);
    __DSB();
    __ISB();

    if (s_heldIdx >= 0)
    {
        s_heldIdx = -1;
#if EZHV_CAM_DEBUG
        g_ezhvReleaseCnt++;
#endif
    }
    /* The released buffer can be written by the EZH-V right away */
    CAMERA_DvpRearmIfParked();

    EnableIRQ(EZHV_IRQn);
}

void *CAMERA_DvpGetFrame(bool release_prev)
{
    void *frame = NULL;

    DisableIRQ(EZHV_IRQn);
    __DSB();
    __ISB();

    if (release_prev)
    {
        /* No enqueue from the pipeline: assume the previous frame is consumed */
        s_heldIdx = -1;
    }

    if ((s_heldIdx >= 0) && (s_readyIdx >= 0))
    {
        /* The pipeline has not released the previous frame yet (no enqueue received).
         * Do not hand out another buffer, otherwise the held one would lose protection. */
#if EZHV_CAM_DEBUG
        g_ezhvBusyCnt++;
#endif
    }
    else if (s_readyIdx >= 0)
    {
        s_heldIdx  = s_readyIdx;
        s_readyIdx = -1;
        g_newVideoFrame = 0;
        g_dvpTransfer.userIdx = (uint32_t)s_heldIdx;
        /* pBuf is declared volatile for the EZH-V side; the buffer itself is owned here */
        frame = (void *)g_dvpTransfer.queue[s_heldIdx].pBuf;
    }

    /* Re-arm a parked EZH-V now that a buffer may have been released */
    CAMERA_DvpRearmIfParked();

    EnableIRQ(EZHV_IRQn);
    return frame;
}

static void EZHV_Callback(void *userData)
{
    int32_t done = (int32_t)g_dvpTransfer.driverIdx;

    /* The EZH-V cleared pBuf/len itself and is now waiting for the next VSYNC */
    g_ezhvArmed = false;
    g_newVideoFrame = 1;
    /* A newer frame replaces any undelivered one (that buffer becomes free again) */
    s_readyIdx = done;
#if EZHV_CAM_DEBUG
    g_ezhvLastDoneIdx = (uint32_t)done;
    g_ezhvFrameCnt++;
#endif

    int32_t next = CAMERA_DvpFindFree(done);
    if (next >= 0)
    {
        CAMERA_DvpArm((uint32_t)next);
    }
    else
    {
        /* Every other buffer is held by the pipeline: park the EZH-V (it skips frames) */
        g_stCamBuf->len  = 0;
        g_stCamBuf->pBuf = NULL;
#if EZHV_CAM_DEBUG
        g_ezhvParkCnt++;
#endif
    }

    /* Wake up a dequeue waiting for a new frame (runs in ISR context) */
    if (s_frameNotify != NULL)
    {
        s_frameNotify();
    }
}

static void CAMERA_InterruptsInit(void)
{
    /* XSYNC gpio interrupt setting for EZH-V */
    GPIO_SetPinInterruptConfig(DEMO_XSYNC_PORT, DEMO_XSYNC_PIN, kGPIO_InterruptRisingEdge);
    GPIO_EnableInterruptControlNonSecure(GPIO2, 0x3);
    GPIO_EnablePinControlNonSecure(GPIO2, 1 << DEMO_XSYNC_PIN);
    GPIO_EnablePinControlNonPrivilege(GPIO2, 1 << DEMO_XSYNC_PIN);
    GPIO_EnableInterruptControlNonPrivilege(GPIO2, 0x3);

    /* flexio irq to ezhv's trigger */
    INPUTMUX_Init(INPUTMUX0);
    RESET_ClearPeripheralReset(kINPUTMUX0_RST_SHIFT_RSTn);    
    INPUTMUX_AttachSignal(INPUTMUX0, 0, kINPUTMUX_Gpio2IrqToEzhv);
    INPUTMUX_AttachSignal(INPUTMUX0, 1, kINPUTMUX_FlexioIrqToEzhv);
    INPUTMUX_Deinit(INPUTMUX0);

    /* eanble ezhv interrupt to ARM */
    EZHV_EnableEzhv2ArmIntChan(kEZHV_EzhvToArmIntChan0); 
    EnableIRQ(EZHV_IRQn);
    NVIC_SetPriority(EZHV_IRQn, 2);
    EZHV_SetCallback(EZHV_Callback, 0, NULL);
}
#endif /* defined(HAL_ENABLE_CAMERA_DEV_EzhV_Ov7670) && (HAL_ENABLE_CAMERA_DEV_EzhV_Ov7670 == 1) */
