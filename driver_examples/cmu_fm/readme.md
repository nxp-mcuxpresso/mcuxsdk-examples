# cmu_fm_interrupt

## Overview
The cmu_fm driver example is to demonstrate usage of the SDK CMU_FM driver with interrupt callback functions. In this example, the minimum number of reference clock cycles is calculated as metering window. The CMU_FM count the target clock cycles and generate an interrupt within the given reference clock cycles. The expected and the measured frequency of the monitored clock are printed out in the terminal.

## Supported Boards
- [FRDM-MCXE31B](../../_boards/frdmmcxe31b/driver_examples/cmu_fm/example_board_readme.md)
- [FRDM-MCXE32B](../../_boards/frdmmcxe32b/driver_examples/cmu_fm/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
