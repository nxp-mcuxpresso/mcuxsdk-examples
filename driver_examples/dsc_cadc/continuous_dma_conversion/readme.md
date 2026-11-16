# cadc_continuous_dma_conversion

## Overview
The CADC continuous DMA demo application demonstrates the usage of the ADC and DMA peripheral while in a Loop Sequential mode. The
CADC is first set to Loop Sequential mode. In Loop Sequential convert configuration, only the initial rising-edge to launch continuous conversions is
observed, and until conversion is aborted, the CADC continues to do conversions on the same CLIST register that initiated the conversion. 
DMA request will be asserted during an CADC conversion READY event noted when any of the ADC_RDY[RDYn] flags is asserted. DMA will transfer
CADC results to memory and if users press any key, demo will average CADC results stored in memory and print average on the terminal.

## Supported Boards
- [TWR-MC56F8200](../../../_boards/twrmc56f8200/driver_examples/cadc/continuous_dma_conversion/example_board_readme.md)
- [TWR-MC56F8400](../../../_boards/twrmc56f8400/driver_examples/cadc/continuous_dma_conversion/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
