# adc_polling

## Overview
The SAR ADC polling example shows the simplest way to use the SAR ADC driver.

In this example, three channels (channel 0, 1, and 2) are used to form a conversion chain, 
these three channels are executed in the normal conversion one-shot mode. The end-of-channel
interrupt, pre-sample, DMA transfer, and watchdog features of each channel in the conversion
chain are disabled. The user should provide a voltage signal to each conversion channel. When
running the project, type any key into the debug console to get these three channels' conversion
result, if the result of the channel conversion is valid, it will be printed to the debug console.

## Supported Boards

- [IMX943-EVK](../../../_boards/imx943evk/driver_examples/sar_adc/polling_trigger/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
