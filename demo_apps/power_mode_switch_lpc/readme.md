# power_mode_switch_lpc

## Overview
The power_mode_switch_lpc application shows the usage of normal power mode control APIs for entering the four kinds of
low power mode: Sleep mode, Deep Sleep mode and Power Down mode, deep power down mode. When the application runs to each low power
mode, the device would cut off the power for specific modules to save energy. The device can be also waken up by
prepared wakeup source from external event.

 Tips:
 This demo is to show how the various power mode can switch to each other. However, in actual low power use case, to save energy and reduce the consumption even more, many things can be done including:
 - Disable the clock for unnecessary module during low power mode. That means, programmer can disable the clocks before entering the low power mode and re-enable them after exiting the low power mode when necessary.
 - Disable the function for unnecessary part of a module when other part would keep working in low power mode. At the most time, more powerful function means more power consumption. For example, disable the digital function for the unnecessary pin mux, and so on.
 - Set the proper pin state (direction and logic level) according to the actual application hardware. Otherwise, the pin current would be activated unexpectedly waste some energy.
 - Other low power consideration based on the actual application hardware.
 - In order to meet typedef power consumption of DateSheet manual, Please configure MCU under the following conditions.
     • Configure all pins as GPIO with pull-up resistor disabled in the IOCON block.
     • Configure GPIO pins as outputs using the GPIO DIR register.
     • Write 1 to the GPIO CLR register to drive the outputs LOW.
     • All peripherals disabled.

## Supported Boards
- [LPC845BREAKOUT](../../_boards/lpc845breakout/demo_apps/power_mode_switch_lpc/example_board_readme.md)
- [LPCXpresso802](../../_boards/lpcxpresso802/demo_apps/power_mode_switch_lpc/example_board_readme.md)
- [LPCXpresso804](../../_boards/lpcxpresso804/demo_apps/power_mode_switch_lpc/example_board_readme.md)
- [LPCXpresso824MAX](../../_boards/lpcxpresso824max/demo_apps/power_mode_switch_lpc/example_board_readme.md)
- [LPCXpresso845MAX](../../_boards/lpcxpresso845max/demo_apps/power_mode_switch_lpc/example_board_readme.md)
- [LPCXpresso860MAX](../../_boards/lpcxpresso860max/demo_apps/power_mode_switch_lpc/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
