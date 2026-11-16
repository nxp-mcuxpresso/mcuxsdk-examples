# phd_phase_detect

## Overview

The PHD phase detect example simulates sensorless BLDC phase detect with PHD driver.

This example requires user to connect comparator 0 positive input to external input signal. Comparator 1 and comparator 2 positive input are connect to external voltage reference to construct virtual neutral.

This example demonstrates the following features:

- Initializes the PHD, configuring PHD works in Sampled, Filtered Mode (FILT_PER > 0, FILT_CNT > 1).
- Enable virtual resistor network, comparing positive input from comparator 0 with the virtual neutral voltage.
- Enables the comparator rising and falling interrupt.
- On each rising edge, trun on board LED; on each falling edge, trun off board LED.
- PHD_CMP0_OUT signal will demonstrate comparator 0 output on package pin.

## Supported Boards
- [FRDM-MCXC353](../../../_boards/frdmmcxc353/driver_examples/phd/phase_detect/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
