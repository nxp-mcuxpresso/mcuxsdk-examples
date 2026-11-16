# flexspi_nor_dma_transfer

## Overview
The flexspi_nor_dma_transfer example shows how to use flexspi driver with dma:

In this example, flexspi will send data and operate the external nor flash connected with FLEXSPI. Some simple flash command will
be executed, such as Write Enable, Erase sector, Program page.
Example will first erase the sector and program a page into the flash, at last check if the data in flash is correct.

## Supported Boards
- [FRDM-RW612](../../../../_boards/frdmrw612/driver_examples/flexspi/nor/dma_transfer/example_board_readme.md)
- [FRDM-RW610FML](../../../../_boards/frdmrw610fml/driver_examples/flexspi/nor/dma_transfer/example_board_readme.md)
- [MIMXRT685-AUD-EVK](../../../../_boards/mimxrt685audevk/driver_examples/flexspi/nor/dma_transfer/example_board_readme.md)
- [RD-RW612-BGA](../../../../_boards/rdrw612bga/driver_examples/flexspi/nor/dma_transfer/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
