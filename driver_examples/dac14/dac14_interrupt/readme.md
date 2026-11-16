# dac14_interrupt

## Overview

The DAC14 interrupt example shows how to use the DAC FIFO interrupt. 
When the application starts to run, it will immediately enter the DAC
ISR and write data into the FIFO which is empty at first. Once the DAC 
FIFO is triggered in the while loop, the data in it shall be read out; 
then the FIFO becomes empty again, and get another round of feed in the 
DAC ISR.

## Supported Boards
- [FRDM-MCXN947](../../../_boards/frdmmcxn947/driver_examples/dac14/dac14_interrupt/example_board_readme.md)
- [FRDM-MCXN947T](../../../_boards/frdmmcxn947t/driver_examples/dac14/dac14_interrupt/example_board_readme.md)
- [MCX-N9XX-EVK](../../../_boards/mcxn9xxevk/driver_examples/dac14/dac14_interrupt/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
