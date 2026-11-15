/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef _APP_H_
#define _APP_H_

#include "fsl_gpio.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/
/*${macro:start}*/
/* Button and LED the secure world releases to the normal world (see the secure app.h). The shared demo code uses the
 * LED_RED names; on this board they drive the USER_LED (HSP__GPIO_0 pin 26). */
/* The normal world must use the non-secure addresses. If the project is compiled with -mcmse, the device header maps
 * WAKE__GPIO / HSP__GPIO_0 to the secure aliases (bit 28 set), and an access from the normal world raises an
 * attribution unit violation (SFSR.AUVIOL). The *_BASE_NS symbols only exist in that case. */
#ifdef WAKE__GPIO_BASE_NS
#define DEMO_SW2_GPIO ((GPIO_Type *)WAKE__GPIO_BASE_NS)
#else
#define DEMO_SW2_GPIO BOARD_USER_BUTTON_6_GPIO
#endif
#define DEMO_SW2_GPIO_PIN BOARD_USER_BUTTON_6_GPIO_PIN

#ifdef HSP__GPIO_0_BASE_NS
#define DEMO_LED_GPIO ((GPIO_Type *)HSP__GPIO_0_BASE_NS)
#else
#define DEMO_LED_GPIO BOARD_USER_LED_GPIO
#endif

/*
 * The USER_LED is active high (NPN driver). The secure world initializes the pin.
 *
 * The shared normal world code calls LED_RED_ON() while the LED button (SW2) is pressed and LED_RED_OFF() while it is
 * released. On this board the two macros are swapped on purpose, so that the LED button turns the LED OFF and the
 * secure world's ALLOW button (SW1) is what decides whether the normal world may use it at all:
 *
 *   ALLOW button (SW1) | LED button (SW2) | LED
 *   -------------------+------------------+-----
 *   pressed            | released         | ON
 *   released           | released         | OFF  (the secure world takes the button and the LED back)
 *   pressed            | pressed          | OFF
 *   released           | pressed          | OFF  (the secure world takes the button and the LED back)
 */
#define DEMO_LED_LEVEL_ON  1U
#define DEMO_LED_LEVEL_OFF 0U
#define LED_RED_ON()       GPIO_PinWrite(DEMO_LED_GPIO, BOARD_USER_LED_GPIO_PIN, DEMO_LED_LEVEL_OFF)
#define LED_RED_OFF()      GPIO_PinWrite(DEMO_LED_GPIO, BOARD_USER_LED_GPIO_PIN, DEMO_LED_LEVEL_ON)
/*${macro:end}*/

/*******************************************************************************
 * Prototypes
 ******************************************************************************/
/*${prototype:start}*/
void BOARD_InitHardware(void);
/*${prototype:end}*/

#endif /* _APP_H_ */
