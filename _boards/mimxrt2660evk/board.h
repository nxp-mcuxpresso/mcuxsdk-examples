/*
 * Copyright 2025-2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _BOARD_H_
#define _BOARD_H_

#include "clock_config.h"
#include "fsl_common.h"
#include "fsl_gpio.h"
#include "fsl_clock.h"
#include "fsl_trdc.h"
#include "fsl_modcon.h"
#include "gpio_handle.h"
#if defined(BOARD_USE_PCAL6524) && BOARD_USE_PCAL6524
#include "fsl_pcal6524.h"
#endif
#if defined(BOARD_USE_PCA9555) && BOARD_USE_PCA9555
#include "fsl_pca9555.h"
#endif

/*******************************************************************************
 * Definitions
 ******************************************************************************/
/*! @brief The board name */
#define BOARD_NAME "MIMXRT2660-EVK"

/*! @brief Size of the on-board XSPI1 PSRAM (APS256XXN / W958D6, 256 Mbit). */
#ifndef BOARD_PSRAM_SIZE
#define BOARD_PSRAM_SIZE (0x02000000UL)
#endif

/*! @brief Enable the NPU SRAM mapping in BOARD_ConfigMPU. */
#ifndef BOARD_CONFIG_NPU_MPU
#define BOARD_CONFIG_NPU_MPU (0U)
#endif

/*! @brief Route every TRDC master to the privileged (domain 0) view.
 *  Selects the exhaustive branch of BOARD_ConfigTRDC() which walks every
 *  MAIN / CMPT / WAKE / AUDIO / COMM / MEDIA master and pins its MDA to
 *  DID=0. Set to 0 to fall back to the minimal init that only covers the
 *  masters actually driven by the CPU. */
#ifndef BOARD_TRDC_ALL_MASTER_TO_PREVELEGE_DOMAIN
#define BOARD_TRDC_ALL_MASTER_TO_PREVELEGE_DOMAIN 1
#endif

/* The UART to use for debug messages. */
#define BOARD_DEBUG_UART_CLK_FREQ CLOCK_GetRootClockFreq(kCLOCK_Root_MAIN_lpuart0_fclk)
#define BOARD_DEBUG_UART_TYPE     kSerialPort_Uart
#ifndef BOARD_DEBUG_UART_INSTANCE
#define BOARD_DEBUG_UART_INSTANCE 0U
#endif
#ifndef BOARD_UART_IRQ
#define BOARD_UART_IRQ LPUART1_IRQn
#endif
#ifndef BOARD_UART_IRQ_HANDLER
#define BOARD_UART_IRQ_HANDLER LPUART1_IRQHandler
#endif
#ifndef BOARD_DEBUG_UART_BAUDRATE
#define BOARD_DEBUG_UART_BAUDRATE (115200U)
#endif

/*! @brief Define the port interrupt number for the board switches */
#ifndef BOARD_USER_BUTTON_GPIO
#define BOARD_USER_BUTTON_GPIO VBAT__GPIO
#endif
#ifndef BOARD_USER_BUTTON_GPIO_PIN
#define BOARD_USER_BUTTON_GPIO_PIN (4U)
#endif
#define BOARD_USER_BUTTON_IRQ         VBAT__GPIO_CH0_IRQn
#define BOARD_USER_BUTTON_IRQ_HANDLER VBAT__GPIO_CH0_IRQHandler
#define BOARD_USER_BUTTON_NAME        "SW5"

#ifndef BOARD_USER_BUTTON_6_GPIO
#define BOARD_USER_BUTTON_6_GPIO WAKE__GPIO
#endif
#ifndef BOARD_USER_BUTTON_6_GPIO_PIN
#define BOARD_USER_BUTTON_6_GPIO_PIN (0U)
#endif
#define BOARD_USER_BUTTON_6_IRQ         WAKE__GPIO_CH0_IRQn
#define BOARD_USER_BUTTON_6_IRQ_HANDLER WAKE__GPIO_CH0_IRQHandler
#define BOARD_USER_BUTTON_6_NAME        "SW6"


/*! @brief The board flash size */
#define BOARD_FLASH_SIZE (0x800000U)

/*! @brief MDIO address of the ETH1 (COMM_ENET, J71) PHY - YT8531 strap pins b'100. */
#define BOARD_ENET0_PHY_ADDRESS (0x04U)

/* USB PHY condfiguration */
#define BOARD_USB_PHY_D_CAL     (0x0CU)
#define BOARD_USB_PHY_TXCAL45DP (0x06U)
#define BOARD_USB_PHY_TXCAL45DM (0x06U)

#define BOARD_ARDUINO_INT_IRQ   (GPIO1_INT3_IRQn)
#define BOARD_ARDUINO_I2C_IRQ   (LPI2C1_IRQn)
#define BOARD_ARDUINO_I2C_INDEX (1)

/* @Brief Board accelerator sensor configuration */
#define BOARD_ACCEL_I2C_BASEADDR LPI2C1
/* Select USB1 PLL (480 MHz) as LPI2C's clock source */
#define BOARD_ACCEL_I2C_CLOCK_SOURCE_SELECT (0U)
/* Clock divider for LPI2C clock source */
#define BOARD_ACCEL_I2C_CLOCK_SOURCE_DIVIDER (5U)
#define BOARD_ACCEL_I2C_CLOCK_FREQ           (CLOCK_GetFreq(kCLOCK_Usb1PllClk) / 8 / (BOARD_ACCEL_I2C_CLOCK_SOURCE_DIVIDER + 1U))

#define BOARD_CODEC_I2C_BASEADDR             LPI2C1
#define BOARD_CODEC_I2C_INSTANCE             1U
#define BOARD_CODEC_I2C_CLOCK_SOURCE_SELECT  (0U)
#define BOARD_CODEC_I2C_CLOCK_SOURCE_DIVIDER (5U)
#define BOARD_CODEC_I2C_CLOCK_FREQ           (40000000U)

#define BOARD_CAMERA_I2C_BASEADDR             HSP__LPI2C_0
// #define BOARD_CAMERA_I2C_CLOCK_SOURCE_DIVIDER (5U)
// #define BOARD_CAMERA_I2C_CLOCK_SOURCE_SELECT  (0U) /* Select USB1 PLL (480 MHz) as LPI2C's clock source */
#define BOARD_CAMERA_I2C_CLOCK_FREQ           (24000000U)

/* @brief Display panel control signals */
#define BOARD_MIPI_PANEL_BL_GPIO            HSP__GPIO_1
#define BOARD_MIPI_PANEL_BL_PIN             28U

#define BOARD_DBI_PANEL_LCD_RST_GPIO       HSP__GPIO_1
#define BOARD_DBI_PANEL_LCD_RST_PIN        23U
#define BOARD_DBI_PANEL_TE_GPIO            HSP__GPIO_1
#define BOARD_DBI_PANEL_TE_PIN             20U
#define BOARD_DBI_PANEL_BLK_GPIO           HSP__GPIO_1
#define BOARD_DBI_PANEL_BLK_PIN            21U
#define BOARD_DBI_PANEL_INT_GPIO           HSP__GPIO_1
#define BOARD_DBI_PANEL_INT_PIN            22U

#if (DEMO_PANEL == DEMO_PANEL_RK055MHD091A0)
#define BOARD_TOUCH_I2C_BASEADDR   HSP__LPI2C_0
#define BOARD_TOUCH_I2C_CLOCK_FREQ CLOCK_GetRootClockFreq(kCLOCK_Root_MAIN_lpi2c0_fclk)
#define BOARD_TOUCH_I2C_CLOCK kCLOCK_MAIN_hsp_lpi2c0
#elif (DEMO_PANEL == DEMO_PANEL_LCD_PAR_S035)
#define BOARD_TOUCH_I2C_BASEADDR   HSP__LPI2C_1
#define BOARD_TOUCH_I2C_CLOCK_FREQ CLOCK_GetRootClockFreq(kCLOCK_Root_MAIN_lpi2c1_fclk)
#define BOARD_TOUCH_I2C_CLOCK kCLOCK_MAIN_hsp_lpi2c1
#elif (DEMO_PANEL == DEMO_PANEL_LCM_RGB_5INCH)
#define BOARD_TOUCH_I2C_BASEADDR   HSP__LPI2C_1
#define BOARD_TOUCH_I2C_CLOCK_FREQ CLOCK_GetRootClockFreq(kCLOCK_Root_MAIN_lpi2c1_fclk)
#define BOARD_TOUCH_I2C_CLOCK kCLOCK_MAIN_hsp_lpi2c1
#endif

#define BOARD_BT_UART_INSTANCE    2
#define BOARD_BT_UART_BAUDRATE    3000000
#define BOARD_BT_UART_CLK_FREQ    CLOCK_GetRootClockFreq(kCLOCK_Root_MAIN_lpuart2_fclk)
#define BOARD_BT_UART_IRQ         LPUART2_IRQn
#define BOARD_BT_UART_IRQ_HANDLER LPUART2_IRQHandler

/*! @brief board has sdcard */
#define BOARD_HAS_SDCARD (1U)

/*! @brief The USER_LED used for board */
#define LOGIC_LED_ON  (0U)
#define LOGIC_LED_OFF (1U)
#ifndef BOARD_USER_LED_GPIO
#define BOARD_USER_LED_GPIO HSP__GPIO_0
#endif
#ifndef BOARD_USER_LED_GPIO_PIN
#define BOARD_USER_LED_GPIO_PIN 26U
#endif


#define USER_LED_INIT(output)                                            \
    GPIO_PinWrite(BOARD_USER_LED_GPIO, BOARD_USER_LED_GPIO_PIN, output); \
    BOARD_USER_LED_GPIO->PDDR |= (1U << BOARD_USER_LED_GPIO_PIN)                       /*!< Enable target USER_LED */
#define USER_LED_ON() GPIO_PortSet(BOARD_USER_LED_GPIO, 1U << BOARD_USER_LED_GPIO_PIN) /*!<Turn on target USER_LED*/
#define USER_LED_OFF() \
    GPIO_PortClear(BOARD_USER_LED_GPIO, 1U << BOARD_USER_LED_GPIO_PIN)                 /*!< Turn off target USER_LED */
#define USER_LED_TOGGLE()                                       \
    GPIO_PinWrite(BOARD_USER_LED_GPIO, BOARD_USER_LED_GPIO_PIN, \
                  0x1 ^ GPIO_PinRead(BOARD_USER_LED_GPIO, BOARD_USER_LED_GPIO_PIN)) /*!< Toggle target USER_LED */

/* Board RGB LED color mapping */
#ifndef BOARD_LED_GREEN_GPIO
#define BOARD_LED_GREEN_GPIO HSP__GPIO_0
#endif
#ifndef BOARD_LED_GREEN_GPIO_PIN
#define BOARD_LED_GREEN_GPIO_PIN 18U
#endif
#ifndef BOARD_LED_BLUE_GPIO
#define BOARD_LED_BLUE_GPIO HSP__GPIO_1
#endif
#ifndef BOARD_LED_BLUE_GPIO_PIN
#define BOARD_LED_BLUE_GPIO_PIN 5U
#endif

#ifndef BOARD_LED_RED_GPIO
#define BOARD_LED_RED_GPIO HSP__GPIO_0
#endif
#ifndef BOARD_LED_RED_GPIO_PIN
#define BOARD_LED_RED_GPIO_PIN 6U
#endif

/*!
 * @brief The Ethernet PHY used by network examples.
 * Set to 0 to use external PHY over RMII (default).
 * Set to 1 to use internal digital 10BASE-T1S PHY.
 */
/* Below comment is for test script to easily define which PHY to be used, please don't delete. */
/* @TEST_ANCHOR */
#ifndef BOARD_NETWORK_USE_TENBASET_PHY
#define BOARD_NETWORK_USE_TENBASET_PHY (0U)
#endif

/* PCAL6524 I/O Expander */
#define BOARD_PCAL6524_I2C             HSP__LPI2C_0
#define BOARD_PCAL6524_I2C_ADDR        (0x22U)
#define BOARD_PCAL6524_I2C_CLOCK_ROOT  kCLOCK_Root_MAIN_lpi2c0_fclk
#define BOARD_PCAL6524_I2C_CLOCK_FREQ  CLOCK_GetRootClockFreq(BOARD_PCAL6524_I2C_CLOCK_ROOT)
#define BOARD_PCAL6524_INT_GPIO        HSP__GPIO_0
#define BOARD_PCAL6524_INT_PIN         27
#define BOARD_PCAL6524_INT_IRQ         HSP__GPIO_0_CH0_IRQn

/* PCAL6524 (U23) Output func pins */
#define BOARD_PCAL6524_CSI_RST_B      (8U + 1U)
#define BOARD_PCAL6524_CSI_PWR_CTL    (8U + 2U)
#define BOARD_PCAL6524_BT_RST         (8U + 3U)
#define BOARD_PCAL6524_WL_RST         (8U + 4U)
#define BOARD_PCAL6524_WIFI_RST_B     (8U + 5U)
#define BOARD_PCAL6524_BT_DEV_WAKE    (8U + 6U)
#define BOARD_PCAL6524_WL_DEV_WAKE    (8U + 7U)
#define BOARD_PCAL6524_LCM_PWR_EN1    (16U + 0U) /* RGB panel power enable */
#define BOARD_PCAL6524_ETH0_RST_B     (16U + 1U)
#define BOARD_PCAL6524_ETH1_RST_B     (16U + 2U)
#define BOARD_PCAL6524_LCD_RST_B      (16U + 3U) /* MIPI-DSI panel LCD reset */
#define BOARD_PCAL6524_CTP_RST_B      (16U + 4U) /* MIPI-DSI panel touch reset */
#define BOARD_PCAL6524_SD_PWREN       (16U + 5U)
#define BOARD_PCAL6524_USB0_PWR       (16U + 6U)
#define BOARD_PCAL6524_LCD_RST        (16U + 7U) /* RGB panel touch reset */
/* PCAL6524 (U23) Input func pins */
#define BOARD_PCAL6524_WIFI_WAKE_B_3V3 (0U + 0U)
#define BOARD_PCAL6524_ETH0_INT_B     (0U + 1U)
#define BOARD_PCAL6524_ETH1_INT_B     (0U + 2U)
#define BOARD_PCAL6524_LCD_TOUCH_INT  (0U + 3U) /* RGB panel touch interrupt */
#define BOARD_PCAL6524_USB0_OC        (0U + 4U)
#define BOARD_PCAL6524_USB0_ID        (0U + 5U)
#define BOARD_PCAL6524_CTP_INT        (0U + 6U) /* MIPI-DSI panel touch interrupt */
#define BOARD_PCAL6524_LCD_LPTE       (0U + 7U)
#define BOARD_PCAL6524_BT_WAKE_B_3V3  (8U + 0U)

/* PCA9555A I/O Expander (U?? — second IO expander, distinct from PCAL6524).
 * Shares the LPI2C0 bus with PCAL6524 but lives at a different I2C address.
 * Its open-drain INT line (EXP_nIRQ2) is wired to PIO3_29 (HSP_GPIO1 pin 29). */
#define BOARD_PCA9555_I2C             HSP__LPI2C_0
#define BOARD_PCA9555_I2C_ADDR        (0x21U)
#define BOARD_PCA9555_I2C_CLOCK_ROOT  kCLOCK_Root_MAIN_lpi2c0_fclk
#define BOARD_PCA9555_I2C_CLOCK_FREQ  CLOCK_GetRootClockFreq(BOARD_PCA9555_I2C_CLOCK_ROOT)
#define BOARD_PCA9555_INT_GPIO        HSP__GPIO_1
#define BOARD_PCA9555_INT_PIN         29
#define BOARD_PCA9555_INT_IRQ         HSP__GPIO_1_CH0_IRQn

#define BOARD_PCA9555_CSI_PWDN     (8U + 0U) /* Parallel CSI camera (J95) power-down */
#define BOARD_PCA9555_BL_EN_RGB    (8U + 1U) /* RGB panel backlight enable */
#define BOARD_PCA9555_LCM_PWR_EN2  (8U + 2U) /* MIPI-DSI panel power enable */

#if defined(BOARD_USE_PCAL6524) && BOARD_USE_PCAL6524
void BOARD_PCAL6524_I2C_Init(void);

/* Initialize a caller-owned PCAL6524 handle. Existing ENET examples keep
 * their own static handle and call this directly. */
void BOARD_InitPCAL6524(pcal6524_handle_t *handle);

/* Lazy-initialized board-level singleton + ISR-ready helpers. The first call
 * to BOARD_GetPCAL6524Handle() invokes BOARD_InitPCAL6524 on the singleton
 * (lockFunc = generic IRQ-masking lock). Subsequent calls return the same
 * pointer without re-initializing. Use these when the PCAL6524 INT line and
 * board.c's MCU GPIO ISR are involved.
 */
pcal6524_handle_t *BOARD_GetPCAL6524Handle(void);
void BOARD_EnablePCAL6524Interrupt(void);

#endif /* BOARD_USE_PCAL6524 */

#if defined(BOARD_USE_PCA9555) && BOARD_USE_PCA9555
void BOARD_PCA9555_I2C_Init(void);

/* Initialize a caller-owned PCA9555 handle. */
void BOARD_InitPCA9555(pca9555_handle_t *handle);

pca9555_handle_t *BOARD_GetPCA9555Handle(void);
void BOARD_EnablePCA9555Interrupt(void);

#endif /* BOARD_USE_PCA9555 */

#if defined(BOARD_USE_PF9453) && BOARD_USE_PF9453
/* PF9453 PMIC on HSP LPI2C1 (SDA = PIO2_24, SCL = PIO2_25), 7-bit slave address 0x32 (default
 * OTP). The board owns only the I2C transport and PF9453 bring-up; fsl_power has no PF9453
 * awareness (it calls generic external-regulator hooks the board registers). */
#define BOARD_PF9453_LPI2C          HSP__LPI2C_1
#define BOARD_PF9453_LPI2C_CLK_FREQ (CLOCK_GetRootClockFreq(kCLOCK_Root_MAIN_lpi2c1_fclk))
#define BOARD_PF9453_LPI2C_BAUDRATE (100000U)
#define BOARD_PF9453_I2C_ADDR       (0x32U)

/* Brings up the PF9453 (I2C transport, BUCK2/BUCK3/LDO1) and registers fsl_power's
 * external-regulator hooks. MUST be called before the boot-clock ramp to HP run, which needs
 * VDD_CORE already at its HP set point - called from BOARD_CommonSetting() as its first action. */
void BOARD_InitPmicSupply(void);

/* Translation layer assigned to power_ext_regulator_hooks_t::setCoreVoltage. Maps the RT2660
 * on-chip DCDC VOUT_ADJ code (POWER_PMUCFG_CORELEVEL_090V/_080V) to the millivolt value the
 * PF9453 driver's PF9453_SetBuck2RunVoltage() expects - the two APIs use different parameter
 * types/units, so this function, not PF9453_SetBuck2RunVoltage itself, is the hook. */
status_t BOARD_PmicSetCoreVoltage(uint8_t voutAdjCode);
#endif /* BOARD_USE_PF9453 */

/* ELE API related macros */
#define RELEASE_RDC                                                        (0x17C40206u)
#define RELEASE_RDC_SIZE                                                   (0x2u)
#define RELEASE_RDC_RESPONSE_HDR                                           (0xE1C40206u)
#define ALL_RDC                                                            (0xAAu)
#define SHIFT_8                                                            (8u)
#define MSG_RESPONSE_MAX                                                   (16u)
#define RESPONSE_SUCCESS                                                   (0xd6u)
#define RESPONSE_ALREADY_GRANTED                                           (0xd329u)
#define MSG_TAG_RESP                                                       (0xE1u)


#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */

/*******************************************************************************
 * API
 ******************************************************************************/
/*!
 * @brief Establish an accessible FRO192M XSPI path before Clock Tool configuration.
 *
 * Routes both XSPI leaf clocks through FRO192M -> BASE -> PERI0/1 and the local
 * MAIN divider selections. Live controllers are drained before their clocks
 * change; the tested /1 parent, /1 leaf and /2 secondary divider settings,
 * sampling/DLL handling and memory access are restored before returning.
 * It does not migrate
 * other core/bus clock roots or shut down PLLs; those are Clock Tool-owned.
 *
 * Clock-gated or disabled controllers are not initialized or made active by this
 * hook. It preserves live memories' existing command protocol and LUT settings;
 * parking a clock is not external-memory initialization or a device reset.
 *
 * @pre FRO192M is enabled and stable. Startup CM85 thread context, initialized
 * QuickAccess code/data, a DTCM stack, valid power/TRDC/register access, and
 * ROM-configured live memories.
 * Participating controllers must be out of reset; reset status is not checked.
 * Other masters and non-maskable activity must not access the affected memories.
 *
 * @post Both XSPI clock roots remain running on FRO192M-derived clocks.
 * On successful return, participating memories are accessible on the safe
 * path, with the original prefetch policy restored. No saved values are passed
 * to BOARD_PostClockToolXSPIClockHook().
 * The ordinary Clock Tool body must keep the entire active FRO192M path usable:
 * enabling the oscillator alone is not sufficient if BASE/PERI, local dividers,
 * XSPI roots, gates or resets are changed underneath active memory access.
 *
 * @note This independent weak default performs the switch, rather than providing
 * an empty hook. An override must preserve the same execution/access guarantees.
 * Switching instructions, callees, literals, data and stack must remain in
 * internal RAM during the hazardous window; section attributes alone do not
 * prove the linked image's closure.
 *
 * @return kStatus_Success The safe path and memory access have been established.
 * @return kStatus_InvalidArgument A live DDR controller has no enabled DLL slave.
 * @return kStatus_Fail DLL calibration reported a range or underflow error.
 *
 * @note The hook does not manage caches or IRQ policy and does not roll back
 * clocks on failure. The caller must prevent interfering accesses throughout
 * the switch. Quiesce uses the reference's bounded idle wait; the tested FRO
 * DLL unlock/lock waits have no software deadline.
 * The DTCM stack is a caller precondition, not a runtime stack-pointer check.
 * Pre uses the programmed FRO192M / 2 path's nominal 96000000 Hz directly;
 * it does not call clock APIs while either memory controller is disabled.
 */
AT_QUICKACCESS_SECTION_CODE(status_t BOARD_PreClockToolXSPIClockHook(void));

/*!
 * @brief Apply two XSPI leaf targets after comparing their requested Hz values.
 *
 * After pointer/divider checks, copies both SDK root objects to local
 * RAM and saves the two by-value Hz arguments while external memory is readable.
 * All subsequent validation and switching use that snapshot, not the original
 * pointers. This ordering is required when either const object resides in Flash;
 * a later cache/controller change must not force another read of its fields.
 *
 * For each instance, resolves the requested target mux's current upstream
 * source frequency and calculates (sourceHz / div) / sndDiv with integer
 * division. Both results must exactly match the supplied Hz values before either
 * leaf is written. This is not a comparison with the old parked leaf frequency,
 * a request to configure an upstream source, or a physical frequency measurement.
 *
 * @param xspi0RootConfig Non-NULL, fully readable native SDK leaf
 * configuration for XSPI0. DIV/SND_DIV are actual nonzero factors, not raw
 * factor-minus-one encodings. clockShutdown must be false. The pointed-to const
 * object may reside in Flash.
 * @param xspi0Hz Expected XSPI0 root output in Hz after the applicable DIV and
 * SND_DIV, not the mux input or intermediate 2x clock. For example,
 * 500 MHz / 2 / 2 means 125000000 Hz, not the intermediate 250 MHz.
 * @param xspi1RootConfig Same contract as xspi0RootConfig, for XSPI1 and from
 * the same Clock Tool plan. clockShutdown must also be false.
 * @param xspi1Hz Expected XSPI1 post-DIV/post-SND_DIV output, in Hz.
 *
 * @pre Clock Tool supplies valid SDK mux/divider settings, including nonzero
 * actual dividers and divider/memory-mode compatibility.
 * It configures, enables and stabilizes all selected ancestors, including
 * required PLL lock and a legal active safety path. This hook does not repeat
 * those configuration or upstream-readiness checks. The frequency calculation
 * only compares the modeled output with the requested leaf Hz.
 *
 * @pre Startup CM85 thread context, initialized RAM code/data, a DTCM stack,
 * valid power/TRDC/register access, ROM-configured live memories and quiet other
 * masters/non-maskable memory users. A Clock Tool body following the default pre
 * hook must preserve the whole active FRO192M safety chain until the XSPI leaves
 * move away from it.
 * Participating controllers must be out of reset; reset status is not checked.
 *
 * @post On successful return, the supplied leaf settings have been applied.
 * Both clock roots remain running; participating controllers recover access.
 * The reference's SysPLL sequence re-locks live XSPI1 PSRAM with
 * DLLCR[0] = 0xC260001C and SMPR = 0x04000000 before restoring prefetch,
 * enabling the controller and pulsing its serial-domain soft reset.
 * These sampling values require a compatible SysPLL target/memory mode.
 * No BASE/PERI/PLL configuration is written.
 * The function uses current hardware state and does not require a saved value
 * or invocation record from the pre hook.
 *
 * @note This weak default may be overridden independently with the same copy,
 * RAM-closure and validation guarantees. Compiler-generated copy
 * helpers, veneers and constants must be included in the final RAM-closure
 * check; a local C object or section attribute alone is not proof.
 *
 * @return kStatus_Success Both requested leaf settings have been applied.
 * @return kStatus_InvalidArgument A shutdown was requested, or an argument,
 * source selection or frequency comparison is invalid.
 * @return kStatus_Fail An upstream source frequency is unavailable.
 * @return kStatus_Timeout The reference's bounded PSRAM DLL lock wait expired.
 *
 * @note Errors detected before switching leave the clocks unchanged. The hook
 * does not manage caches or IRQ policy and has no rollback. It completes the
 * reference's controller-enable sequence even when the DLL wait expires;
 * an error return does not guarantee usable PSRAM. The caller must prevent
 * interfering accesses and handle errors without relying on failed memory.
 * The DTCM stack remains a caller precondition.
 * Clock APIs are used only before disabling controllers. Final linked
 * RAM-closure verification must also cover the force-inlined helpers and their
 * literals. Shared helpers have no static data; snapshots, instance maps and
 * runtime-read constants are local to the hooks on the required DTCM stack.
 */
AT_QUICKACCESS_SECTION_CODE(status_t BOARD_PostClockToolXSPIClockHook(
    const clock_root_config_t *xspi0RootConfig, uint32_t xspi0Hz,
    const clock_root_config_t *xspi1RootConfig, uint32_t xspi1Hz));

uint32_t BOARD_DebugConsoleSrcFreq(void);

void BOARD_InitDebugConsole(void);

/* Disable cache and MPU and clear all MPU regions; needed before whole MPU reconfiguration. */
void BOARD_ResetMPU(void);
#if defined(SDK_I2C_BASED_COMPONENT_USED) && SDK_I2C_BASED_COMPONENT_USED
void BOARD_LPI2C_Init(LPI2C_Type *base, uint32_t clkSrc_Hz);
status_t BOARD_LPI2C_Send(LPI2C_Type *base,
                          uint8_t deviceAddress,
                          uint32_t subAddress,
                          uint8_t subaddressSize,
                          uint8_t *txBuff,
                          uint8_t txBuffSize);
status_t BOARD_LPI2C_Receive(LPI2C_Type *base,
                             uint8_t deviceAddress,
                             uint32_t subAddress,
                             uint8_t subaddressSize,
                             uint8_t *rxBuff,
                             uint8_t rxBuffSize);
status_t BOARD_LPI2C_SendSCCB(LPI2C_Type *base,
                              uint8_t deviceAddress,
                              uint32_t subAddress,
                              uint8_t subaddressSize,
                              uint8_t *txBuff,
                              uint8_t txBuffSize);
status_t BOARD_LPI2C_ReceiveSCCB(LPI2C_Type *base,
                                 uint8_t deviceAddress,
                                 uint32_t subAddress,
                                 uint8_t subaddressSize,
                                 uint8_t *rxBuff,
                                 uint8_t rxBuffSize);
void BOARD_Accel_I2C_Init(void);
status_t BOARD_Accel_I2C_Send(uint8_t deviceAddress, uint32_t subAddress, uint8_t subaddressSize, uint32_t txBuff);
status_t BOARD_Accel_I2C_Receive(
    uint8_t deviceAddress, uint32_t subAddress, uint8_t subaddressSize, uint8_t *rxBuff, uint8_t rxBuffSize);
void BOARD_Codec_I2C_Init(void);
status_t BOARD_Codec_I2C_Send(
    uint8_t deviceAddress, uint32_t subAddress, uint8_t subAddressSize, const uint8_t *txBuff, uint8_t txBuffSize);
status_t BOARD_Codec_I2C_Receive(
    uint8_t deviceAddress, uint32_t subAddress, uint8_t subAddressSize, uint8_t *rxBuff, uint8_t rxBuffSize);
void BOARD_Camera_I2C_Init(void);
status_t BOARD_Camera_I2C_SendSCCB(
    uint8_t deviceAddress, uint32_t subAddress, uint8_t subAddressSize, const uint8_t *txBuff, uint8_t txBuffSize);
status_t BOARD_Camera_I2C_ReceiveSCCB(
    uint8_t deviceAddress, uint32_t subAddress, uint8_t subAddressSize, uint8_t *rxBuff, uint8_t rxBuffSize);
#if defined(BOARD_TOUCH_I2C_BASEADDR)
void BOARD_PanelTouch_I2C_Init(void);
status_t BOARD_PanelTouch_I2C_Send(
    uint8_t deviceAddress, uint32_t subAddress, uint8_t subAddressSize, const uint8_t *txBuff, uint8_t txBuffSize);
status_t BOARD_PanelTouch_I2C_Receive(
    uint8_t deviceAddress, uint32_t subAddress, uint8_t subAddressSize, uint8_t *rxBuff, uint8_t rxBuffSize);
#endif /* BOARD_TOUCH_I2C_BASEADDR */
#endif /* SDK_I2C_BASED_COMPONENT_USED */

void BOARD_SD_Pin_Config(uint32_t speed, uint32_t strength);
void BOARD_MMC_Pin_Config(uint32_t speed, uint32_t strength);
void BOARD_RequestTRDC(void);
void BOARD_CommonSetting(void);

/*! @brief Bring up an APS256XXN DDR Octal 16-bit PSRAM on the given XSPI.
 *
 * Configures XSPI1 pin mux (via BOARD_InitXSPI1PsRamPins), releases XSPI from
 * reset, sets up the DDR-mode controller, programs the APS256XXN LUT, and
 * switches the device into X16 mode. Ported from fpga_rt700/board.c.
 *
 * @param base MAIN__XSPI_0 or MAIN__XSPI_1. Pin mux is only applied for
 *             MAIN__XSPI_1 (that's the on-board PSRAM per MCUX-88783
 *             Arduino.xlsx APS256XXN pin table).
 */
void BOARD_Init16bitsPsRam(XSPI_Type *base);

/*! @brief Last-captured APS256XXN identity from BOARD_Init16bitsPsRam.
 *
 * BOARD_Init16bitsPsRam runs before BOARD_InitDebugConsole in most SDK
 * example bring-up sequences, so it cannot PRINTF directly. It reads
 * MR1 (Vendor ID) and MR2 (Density) and stashes them here for the app
 * to log later via BOARD_LogPsRamID(), or for a debugger to inspect.
 *
 * Zero until the first successful BOARD_Init16bitsPsRam(XSPI1).
 * Expected values per APS256XXN spec §7.7 Tables 9/12:
 *   MR1[4:0] = 0x0D (APM Vendor ID), MR2[2:0] = 0x7 (256 Mb Density);
 *   full bytes read 0x8D / 0xDF on this board.
 */
/*! @brief PSRAM init progress marker: 0 = global reset never completed,
 * 1 = global reset OK, 2 = warm-up read started, 3 = MR write started,
 * 4 = identity read done. */
extern volatile uint32_t g_boardPsRamInitStage;

extern volatile uint8_t g_boardPsRamMR1;
extern volatile uint8_t g_boardPsRamMR2;
extern volatile bool    g_boardPsRamIdOk;

/*! @brief Flush the last-captured PSRAM identity to the debug console.
 *
 * Call this from the application after BOARD_InitDebugConsole() to
 * print the MR1/MR2 bytes captured by BOARD_Init16bitsPsRam and whether
 * they matched the expected APS256XXN signature. Safe to call before
 * BOARD_Init16bitsPsRam has run (prints zeros with a mismatch tag).
 */
void BOARD_LogPsRamID(void);

void BOARD_EarlyConfigTCM(void);
void BOARD_EarlyConfigLLC(void);

void BOARD_ConfigMPU(void);
void BOARD_ConfigTRDC(void);

#if defined(__cplusplus)
}
#endif /* __cplusplus */

#endif /* _BOARD_H_ */
