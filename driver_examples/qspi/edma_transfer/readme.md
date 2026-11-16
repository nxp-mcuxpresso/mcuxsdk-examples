# qspi_edma_transfer

## Overview
The qspi_edma example shows how to use qspi driver with EDMA:

In this example, qspi will send data and operate the external flash connected with QSPI. Some simple flash command will
be executed, such as Write Enable, Erase sector, Program page.
Example will first erase the sector and programe a page into the flash, at last check if the data in flash is correct.

## Supported Boards
- [EVK-MCIMX7ULP](../../../_boards/evkmcimx7ulp/driver_examples/qspi/edma_transfer/example_board_readme.md)
- [FRDM-MCXE31B](../../../_boards/frdmmcxe31b/driver_examples/qspi/edma_transfer/example_board_readme.md)
- [FRDM-MCXE32B](../../../_boards/frdmmcxe32b/driver_examples/qspi/edma_transfer/example_board_readme.md)
- [FRDM-MCXE247](../../../_boards/frdmmcxe247/driver_examples/qspi/edma_transfer/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
