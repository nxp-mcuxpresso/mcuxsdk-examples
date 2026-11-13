/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "fsl_device_registers.h"
#include "app.h"
#include "pin_mux.h"
#include "fsl_clock.h"
#include "fsl_power.h"
#include "board.h"
#include "fsl_debug_console.h"
#include "display_support.h"
#include "mpp_config.h"
#if (defined HAL_ENABLE_2D_IMGPROC) && (HAL_ENABLE_GFX_DEV_FlexGPU == 1)
#include "vglite_support.h"
#endif

/* MEDIA TRDC: grant every MDAC slot non-secure/non-privileged access so that the
 * MEDIA bus masters (DCIF, ISI/MIPI CSI-2, GPU) can access memory. This is
 * otherwise only done as a side effect of BOARD_PrepareVGLiteController(), which
 * is not called when the GPU backend is disabled. */
#define MDAC_NON_PROCESSOR_VALUE ((1u << 31) | (0u << 8) | (0u << 6) | (1u << 4) | (0u << 0))
#define CR_GVLDM                 (1u << 0)

static void BOARD_InitMediaTrdc(void)
{
    for (uint8_t inst = 0; inst <= 14; inst++)
    {
        *(volatile uint32_t *)(MEDIA__TRDC_MGR_BASE + 0x800 + 0x20 * inst) = MDAC_NON_PROCESSOR_VALUE;
    }
    *(volatile uint32_t *)(MEDIA__TRDC_MGR_BASE) = CR_GVLDM;
}

/* Called by the MPP framework before any HAL device is opened. */
void BOARD_InitHardware(void)
{
    /* MPU, power, clock tree, TRDC and debug console */
    BOARD_CommonSetting();

    /* Neutron NPU: TRDC master access, power and clocks (as in the SDK tflm_label_image example) */
    CMPT__TRDC_MGR->MDA_DFMT1[kTRDC_CMPT_MasterNPU].MDA_W_DFMT1[0] = TRDC_MDA_W_DFMT1_DID(0) | TRDC_MDA_W_DFMT1_VLD_MASK;
    POWER_SetDomainRunMode(kPOWER_DomainNpu, kPDCON_EventNoneOrActive);
    CLOCK_EnableClock(kCLOCK_CMPT_npu_core);
    CLOCK_EnableClock(kCLOCK_CMPT_npu_mem);

    /* NPU local SRAM and MMR window (non-secure alias, RM Table 6) as Device memory,
     * so that the firmware loader writes and the status polling stay in order.
     * Region 12 is not used by BOARD_ConfigMPU(). */
    ARM_MPU_SetRegion(12U, ARM_MPU_RBAR(0x20900000, ARM_MPU_SH_NON, 0U, 0U, 1U), ARM_MPU_RLAR(0x2091FFFF, 0U));

#if (DEMO_PANEL == DEMO_PANEL_RK055MHD091A0)
    BOARD_InitMIPIPanelPins();
#elif (DEMO_PANEL == DEMO_PANEL_LCD_PAR_S035)
    BOARD_InitDcifDbiPins();
    BOARD_InitTouchPins();
#elif (DEMO_PANEL == DEMO_PANEL_LCM_RGB_5INCH)
    BOARD_InitDcifDpiPins();
    BOARD_InitTouchPins();
#endif

    /* GPIO expander used for the camera reset and power control */
    BOARD_Init6524Pins();

    BOARD_InitMediaTrdc();

#if (defined HAL_ENABLE_2D_IMGPROC) && (HAL_ENABLE_GFX_DEV_FlexGPU == 1)
    /* FlexGPU clock, MEDIA TRDC and IRQ, as the SDK vglite examples do at startup */
    if (BOARD_PrepareVGLiteController() != kStatus_Success)
    {
        PRINTF("BOARD_PrepareVGLiteController() failed\r\n");
    }
#endif
}

void BOARD_Init(void)
{
    BOARD_InitHardware();
}
