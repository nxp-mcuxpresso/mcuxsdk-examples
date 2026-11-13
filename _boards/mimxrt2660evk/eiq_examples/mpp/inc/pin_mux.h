/*
 * Copyright 2026 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _PIN_MUX_H_
#define _PIN_MUX_H_

/*!
 * @addtogroup pin_mux
 * @{
 */

/***********************************************************************************************************************
 * API
 **********************************************************************************************************************/

#if defined(__cplusplus)
extern "C" {
#endif

/*!
 * @brief Calls initialization functions.
 *
 */
void BOARD_InitBootPins(void);

/*!
 * @brief Configures pin routing and optionally pin electrical features.
 *
 */
void BOARD_InitPins(void);

/*!
 * @brief Configures pin routing and optionally pin electrical features for DEBUG UART.
 *
 */
void BOARD_InitDEBUG_UARTPins(void);

/*!
 * @brief Configures pin routing and optionally pin electrical features for UART.
 *
 */
void BOARD_InitUARTPins(void);

/*!
 * @brief Configures pin routing and optionally pin electrical features for camera.
 *
 */
void BOARD_InitCameraPins(void);

/*!
 * @brief Configures pin routing and optionally pin electrical features for MIPI panel.
 *
 */
void BOARD_InitMIPIPanelPins(void);

/*!
 * @brief Configures pin routing and optionally pin electrical features for DCIF/DBI panel.
 *
 */
void BOARD_InitDcifDbiPins(void);

/*!
 * @brief Configures pin routing and optionally pin electrical features for DCIF/DPI panel.
 *
 */
void BOARD_InitDcifDpiPins(void);

/*!
 * @brief Configures pin routing and optionally pin electrical features for touch.
 *
 */
void BOARD_InitTouchPins(void);

/*!
 * @brief Configures pin routing and optionally pin electrical features for PSRAM.
 *
 */
void BOARD_InitPsRamPins_Xspi2(void);
void BOARD_Init6524Pins(void);
void BOARD_InitPCA9555Pins(void);

#if defined(__cplusplus)
}
#endif

/*!
 * @}
 */
#endif /* _PIN_MUX_H_ */

/*EOF*/
