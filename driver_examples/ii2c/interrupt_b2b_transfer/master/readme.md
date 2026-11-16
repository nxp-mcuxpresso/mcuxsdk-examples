# ii2c_interrupt_b2b_transfer_master

## Overview
The i2c_interrupt_b2b_transfer_master example shows how to use i2c driver as master to do board to board transfer 
with interrupt:

In this example, one i2c instance as master and another i2c instance on the other board as slave. Master sends a 
piece of data to slave, and receive a piece of data from slave. This example checks if the data received from 
slave is correct.

## Supported Boards
- [EVK-MIMX8MM](../../../../_boards/evkmimx8mm/driver_examples/i2c/interrupt_b2b_transfer/master/example_board_readme.md)
- [EVK-MIMX8MN](../../../../_boards/evkmimx8mn/driver_examples/i2c/interrupt_b2b_transfer/master/example_board_readme.md)
- [EVK-MIMX8MNDDR3L](../../../../_boards/evkmimx8mnddr3l/driver_examples/i2c/interrupt_b2b_transfer/master/example_board_readme.md)
- [EVK-MIMX8MP](../../../../_boards/evkmimx8mp/driver_examples/i2c/interrupt_b2b_transfer/master/example_board_readme.md)
- [EVK-MIMX8MQ](../../../../_boards/evkmimx8mq/driver_examples/i2c/interrupt_b2b_transfer/master/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
