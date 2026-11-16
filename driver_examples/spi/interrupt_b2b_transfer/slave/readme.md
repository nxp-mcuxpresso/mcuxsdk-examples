# spi_interrupt_b2b_transfer_slave

## Overview
The spi_interrupt_board2board_slave example shows how to use spi driver as slave to do board to board transfer with 
interrupt:

In this example, one spi instance as slave and another spi instance on other board as master. Master sends a piece of
data to slave, and receive a piece of data from slave. This example checks if the data received from master is correct.

## Supported Boards
- [FRDM-K32L2B](../../../../_boards/frdmk32l2b/driver_examples/spi/interrupt_b2b_transfer/slave/example_board_readme.md)
- [FRDM-KE02Z40M](../../../../_boards/frdmke02z40m/driver_examples/spi/interrupt_b2b_transfer/slave/example_board_readme.md)
- [FRDM-MCXC041](../../../../_boards/frdmmcxc041/driver_examples/spi/interrupt_b2b_transfer/slave/example_board_readme.md)
- [FRDM-MCXC242](../../../../_boards/frdmmcxc242/driver_examples/spi/interrupt_b2b_transfer/slave/example_board_readme.md)
- [FRDM-MCXC444](../../../../_boards/frdmmcxc444/driver_examples/spi/interrupt_b2b_transfer/slave/example_board_readme.md)
- [TWR-KM34Z50MV3](../../../../_boards/twrkm34z50mv3/driver_examples/spi/interrupt_b2b_transfer/slave/example_board_readme.md)
- [TWR-KM34Z75M](../../../../_boards/twrkm34z75m/driver_examples/spi/interrupt_b2b_transfer/slave/example_board_readme.md)
- [TWR-KM35Z75M](../../../../_boards/twrkm35z75m/driver_examples/spi/interrupt_b2b_transfer/slave/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
