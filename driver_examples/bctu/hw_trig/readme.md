# acmp_interrupt

## Overview

In hw_trig example, a counter is used to generate a 10KHz,
70% duty cycle PWM, and a trigger is generated at 50% of
the PWM period. This trigger is routed to bctu as the
hardware trigger source, which is then trigger ADC to
convert.

## Supported Boards
- [FRDM-MCXE31B](../../../_boards/frdmmcxe31b/driver_examples/bctu/hw_trig/example_board_readme.md)
- [FRDM-MCXE32B](../../../_boards/frdmmcxe32b/driver_examples/bctu/hw_trig/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
