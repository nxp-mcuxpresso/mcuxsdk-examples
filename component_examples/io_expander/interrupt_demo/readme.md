# io_expander_interrupt_demo

## Overview
The io_expander_interrupt_demo application demonstrates per-pin interrupt
handling on an off-chip I/O expander. The demo configures one input pin
with any-edge detection and one output pin; the installed per-pin callback
drives the output pin and the on-board user LED to track the input level —
both go active while the input is asserted, inactive when it is released.

## Supported Boards
- FRDM-IMXRT1152
- MIMXRT2660-EVK

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
