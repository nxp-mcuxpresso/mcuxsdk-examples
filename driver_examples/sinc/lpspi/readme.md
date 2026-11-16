# sinc_lpspi

## Overview
The SINC LPSPI example demonstrates how to use the SINC driver to convert SPI output bitstreams to a data stream.
The LPSPI output the default value continuously, and the SINC module is connected to the LPSPI's output to resume default data.
The SINC module works in trigger mode, and once a user inputs any key via the terminal, one SINC conversion will be triggered.
The bitstream source is set as an external bitstream that connects to the SPI MOSI signal, and the input clock source is set as MCK_OUT0.
Theoretically, the triggered SINC result should be equal to the SPI's output value, but there may be some deviations between different conversions.

## Supported Boards
- [FRDM-MCXN947](../../../_boards/frdmmcxn947/driver_examples/sinc/lpspi/example_board_readme.md)
- [FRDM-MCXN947T](../../../_boards/frdmmcxn947t/driver_examples/sinc/lpspi/example_board_readme.md)
- [MCX-N9XX-EVK](../../../_boards/mcxn9xxevk/driver_examples/sinc/lpspi/example_board_readme.md)
- [IMX943-EVK](../../../_boards/imx943evk/driver_examples/sinc/lpspi/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
