# lpadc_edma

## Overview

The lpadc_edma example shows how to use ADC to trigger a DMA transfer. 

In this example, user should indicate a channel to provide a voltage signal(can be controlled by user) as the LPADC's sample input
and active the low power timer to trigger the ADC conversion upon the set Time reached(can be changed by user). A programmable watermark
threshold supports configurable notification of data availability. When FCTRLn[FCOUNT] is greater than FCTRLn[FWMARK], the associated RDY
flag is asserted which would generate a DMA request and trigger the eDMA to move the ADC conversion result from ADC result FIFO to user
indicated memory. Then the major loop waits for the transfer to be done. The results would be printed on terminal when any key pressed.

## Supported Boards
- [FRDM-MCXN947](../../../_boards/frdmmcxn947/driver_examples/lpadc/edma/example_board_readme.md)
- [FRDM-MCXN947T](../../../_boards/frdmmcxn947t/driver_examples/lpadc/edma/example_board_readme.md)
- [MCX-N5XX-EVK](../../../_boards/mcxn5xxevk/driver_examples/lpadc/edma/example_board_readme.md)
- [MCX-N9XX-EVK](../../../_boards/mcxn9xxevk/driver_examples/lpadc/edma/example_board_readme.md)
- [FRDM-MCXA153](../../../_boards/frdmmcxa153/driver_examples/lpadc/edma/example_board_readme.md)
- [FRDM-MCXA156](../../../_boards/frdmmcxa156/driver_examples/lpadc/edma/example_board_readme.md)
- [FRDM-MCXA346](../../../_boards/frdmmcxa346/driver_examples/lpadc/edma/example_board_readme.md)
- [FRDM-MCXA174](../../../_boards/frdmmcxa174/driver_examples/lpadc/edma/example_board_readme.md)
- [FRDM-MCXA344](../../../_boards/frdmmcxa344/driver_examples/lpadc/edma/example_board_readme.md)
- [FRDM-MCXA266](../../../_boards/frdmmcxa266/driver_examples/lpadc/edma/example_board_readme.md)
- [FRDM-MCXA366](../../../_boards/frdmmcxa366/driver_examples/lpadc/edma/example_board_readme.md)
- [FRDM-MCXA577](../../../_boards/frdmmcxa577/driver_examples/lpadc/edma/example_board_readme.md)
- [FRDM-MCXC162](../../../_boards/frdmmcxc162/driver_examples/lpadc/edma/example_board_readme.md)
- [FRDM-MCXA287](../../../_boards/frdmmcxa287/driver_examples/lpadc/edma/example_board_readme.md)
- [FRDM-MCXN236](../../../_boards/frdmmcxn236/driver_examples/lpadc/edma/example_board_readme.md)
- [FRDM-IMXRT1186](../../../_boards/frdmimxrt1186/driver_examples/lpadc/edma/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
