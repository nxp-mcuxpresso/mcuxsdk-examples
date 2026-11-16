# cmsis_i2c_dma_b2b_transfer_slave

## Overview
CMSIS-Driver defines generic peripheral driver interfaces for middleware making it reusable across a wide 
range of supported microcontroller devices. The API connects microcontroller peripherals with middleware 
that implements for example communication stacks, file systems, or graphic user interfaces. 
More information and usage method please refer to http://www.keil.com/pack/doc/cmsis/Driver/html/index.html.

The cmsis_i2c_dma_b2b_transfer_slave example shows how to use i2c driver as slave to do board to board transfer 
with a DMA master:

In this example, one i2c instance as slave and another i2c instance on the other board as master. Master sends a 
piece of data to slave, and receive a piece of data from slave. This example checks if the data received from 
slave is correct.

## Supported Boards
- [FRDM-K32L2B](../../../../_boards/frdmk32l2b/cmsis_driver_examples/i2c/dma_b2b_transfer/slave/example_board_readme.md)
- [FRDM-MCXC242](../../../../_boards/frdmmcxc242/cmsis_driver_examples/i2c/dma_b2b_transfer/slave/example_board_readme.md)
- [FRDM-MCXC444](../../../../_boards/frdmmcxc444/cmsis_driver_examples/i2c/dma_b2b_transfer/slave/example_board_readme.md)
- [TWR-KM35Z75M](../../../../_boards/twrkm35z75m/cmsis_driver_examples/i2c/dma_b2b_transfer/slave/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
