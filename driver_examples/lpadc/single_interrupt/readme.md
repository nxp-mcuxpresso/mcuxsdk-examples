# lpadc_single_interrupt

## Overview

The lpadc_single_interrupt example shows how to use interrupt with LPADC driver.

In this example, user should indicate a channel to provide a voltage signal (can be controlled by user) as the LPADC's
sample input. When running the project, typing any key into debug console would trigger the conversion. ADC watermark 
interrupt would be asserted once the number of datawords stored in the ADC Result FIFO is greater than watermark value.
In ADC ISR, the watermark flag would be cleared by reading the conversion result value. Also, result information would
be printed when the execution return to the main function.

## Supported Boards
- [EVK9-MIMX8ULP](../../../_boards/evk9mimx8ulp/driver_examples/lpadc/single_interrupt/example_board_readme.md)
- [EVK-MCIMX7ULP](../../../_boards/evkmcimx7ulp/driver_examples/lpadc/single_interrupt/example_board_readme.md)
- [EVK-MIMX8ULP](../../../_boards/evkmimx8ulp/driver_examples/lpadc/single_interrupt/example_board_readme.md)
- [EVK-MIMXRT685](../../../_boards/evkmimxrt685/driver_examples/lpadc/single_interrupt/example_board_readme.md)
- [FRDM-MCXW71](../../../_boards/frdmmcxw71/driver_examples/lpadc/single_interrupt/example_board_readme.md)
- [MCX-W71-EVK](../../../_boards/mcxw71evk/driver_examples/lpadc/single_interrupt/example_board_readme.md)
- [KW45B41Z-EVK](../../../_boards/kw45b41zevk/driver_examples/lpadc/single_interrupt/example_board_readme.md)
- [KW47-EVK](../../../_boards/kw47evk/driver_examples/lpadc/single_interrupt/example_board_readme.md)
- [MCX-W72-EVK](../../../_boards/mcxw72evk/driver_examples/lpadc/single_interrupt/example_board_readme.md)
- [MIMXRT685-AUD-EVK](../../../_boards/mimxrt685audevk/driver_examples/lpadc/single_interrupt/example_board_readme.md)
- [KW47-LOC](../../../_boards/kw47loc/driver_examples/lpadc/single_interrupt/example_board_readme.md)
- [MCXW72-LOC](../../../_boards/mcxw72loc/driver_examples/lpadc/single_interrupt/example_board_readme.md)
- [FRDM-MCXW72](../../../_boards/frdmmcxw72/driver_examples/lpadc/single_interrupt/example_board_readme.md)
- [FRDM-KW43](../../../_boards/frdmkw43/driver_examples/lpadc/single_interrupt/example_board_readme.md)
- [KW43-LOC](../../../_boards/kw43loc/driver_examples/lpadc/single_interrupt/example_board_readme.md)
- [FRDM-MCXW70](../../../_boards/frdmmcxw70/driver_examples/lpadc/single_interrupt/example_board_readme.md)
- [MCXW70-LOC](../../../_boards/mcxw70loc/driver_examples/lpadc/single_interrupt/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
