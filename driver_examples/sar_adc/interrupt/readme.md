# adc_interrupt

## Overview

The SAR ADC interrupt example shows the simplest way to use the SAR ADC driver.

In this example, three channels (channels 0, 1, and 2) are used to form a conversion chain,
these three channels are executed in the normal conversion scan mode. The end-of-channel
interrupt, pre-sample, DMA transfer and watchdog features of each channel in the conversion
chain are disabled, and the end-of-chain interrupt is enabled. The user should provide a
voltage signal as input to each conversion channel. When running the project, type any key
into the debug console to get these three channels' conversion result, when the conversions
in the chain are completed, the end-of-chain interrupt will be triggered, and if the result
of channel conversion is valid, it will be printed to the debug console.

## Supported Boards

- [IMX952LPD5EVK-19](../../../_boards/imx952evk/driver_examples/sar_adc/interrupt/example_board_readme.md)
- [IMX952LPD5EVK-15](../../../_boards/imx952evk/driver_examples/sar_adc/interrupt/example_board_readme.md)
- [IMX95LPD5EVK-19](../../../_boards/imx95lpd5evk19/driver_examples/sar_adc/interrupt/example_board_readme.md)
- [FRDM-IMX95](../../../_boards/frdmimx95/driver_examples/sar_adc/interrupt/example_board_readme.md)
- [FRDM-IMX952](../../../_boards/frdmimx952/driver_examples/sar_adc/interrupt/example_board_readme.md)
- [FRDM-IMX937](../../../_boards/frdmimx937/driver_examples/sar_adc/interrupt/example_board_readme.md)
- [MCIMX93-EVK](../../../_boards/mcimx93evk/driver_examples/sar_adc/interrupt/example_board_readme.md)
- [FRDM-IMX93W](../../../_boards/frdmimx93w/driver_examples/sar_adc/interrupt/example_board_readme.md)
- [IMX943-EVK](../../../_boards/imx943evk/driver_examples/sar_adc/interrupt/example_board_readme.md)
- [FRDM-MCXE31B](../../../_boards/frdmmcxe31b/driver_examples/sar_adc/interrupt/example_board_readme.md)
- [FRDM-MCXE32B](../../../_boards/frdmmcxe32b/driver_examples/sar_adc/interrupt/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
