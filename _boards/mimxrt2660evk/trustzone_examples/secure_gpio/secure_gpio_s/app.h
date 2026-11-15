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
/* Start of the normal world vector table is passed with -DDEMO_CODE_START_NS (see reconfig.cmake). */

/*
 * Button used by the secure world to decide whether the normal world may use SW2 and the LED (VBAT__GPIO), the
 * "ALLOW" button. While it is pressed the normal world reads SW2 and drives the LED (ON while SW2 is released, OFF
 * while it is pressed, see the normal world app.h); when it is released the secure world takes both back and
 * switches the LED off.
 */
#define DEMO_SW1_GPIO     BOARD_USER_BUTTON_GPIO
#define DEMO_SW1_GPIO_PIN BOARD_USER_BUTTON_GPIO_PIN

/* Button released to the normal world (WAKE__GPIO). */
#define DEMO_SW2_GPIO          BOARD_USER_BUTTON_6_GPIO
#define DEMO_SW2_GPIO_PIN      BOARD_USER_BUTTON_6_GPIO_PIN
#define DEMO_SW2_GPIO_NSE_MASK (1UL << BOARD_USER_BUTTON_6_GPIO_PIN)

/*
 * LED released to the normal world (HSP__GPIO_0). The board has only the USER_LED (HSP__GPIO_0 pin 26). The shared
 * demo code uses the LED_RED / DEMO_LED_RED names (and a blue LED); on this board LED_RED is the USER_LED and the
 * blue LED does not exist.
 *
 * The USER_LED is driven by an NPN transistor, so it is active high. The levels are defined here (the board LOGIC_LED_*
 * macros are not used) and are initialized switched off.
 */
#define DEMO_LED_LEVEL_ON  1U
#define DEMO_LED_LEVEL_OFF 0U

#define DEMO_LED_RED_GPIO          BOARD_USER_LED_GPIO
#define DEMO_LED_RED_GPIO_PIN      BOARD_USER_LED_GPIO_PIN
#define DEMO_LED_RED_GPIO_NSE_MASK (1UL << BOARD_USER_LED_GPIO_PIN)

#define LED_RED_INIT(output) \
    GPIO_PinInit(DEMO_LED_RED_GPIO, DEMO_LED_RED_GPIO_PIN, &(gpio_pin_config_t){kGPIO_DigitalOutput, DEMO_LED_LEVEL_OFF})
#define LED_RED_OFF() GPIO_PinWrite(DEMO_LED_RED_GPIO, DEMO_LED_RED_GPIO_PIN, DEMO_LED_LEVEL_OFF)

/* No blue LED on this board. */
#define LED_BLUE_INIT(output) ((void)(output))
#define LED_BLUE_ON()         ((void)0)
#define LED_BLUE_OFF()        ((void)0)

#define DEMO_SYSTICK_CLK_FREQ CLOCK_GetRootClockFreq(kCLOCK_Root_CMPT_cpu_clk)
/*${macro:end}*/

/*******************************************************************************
 * Prototypes
 ******************************************************************************/
/*${prototype:start}*/
void BOARD_InitHardware(void);
/*${prototype:end}*/

#endif /* _APP_H_ */
