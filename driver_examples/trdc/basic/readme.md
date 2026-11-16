# trdc

## Overview
The trdc example shows how to control the memory block checker(MBC) and memory region checker(MRC) access
policy using TRDC.

In this example, a MRC memory region and a MBC memory block are set to unaccessible, then
the hardfault occurs.

On boards whose SoC exposes the processor core through the Master Domain Assignment Controller (MDAC/DAC),
the example additionally programs the core's master domain assignment and prints the resulting domain ID.

## Supported Boards
- [EVK9-MIMX8ULP](../../../_boards/evk9mimx8ulp/driver_examples/trdc/basic/example_board_readme.md)
- [EVK-MIMX8ULP](../../../_boards/evkmimx8ulp/driver_examples/trdc/basic/example_board_readme.md)
- [FRDM-MCXA153](../../../_boards/frdmmcxa153/driver_examples/trdc/basic/example_board_readme.md)
- [FRDM-MCXA156](../../../_boards/frdmmcxa156/driver_examples/trdc/basic/example_board_readme.md)
- [FRDM-MCXA346](../../../_boards/frdmmcxa346/driver_examples/trdc/basic/example_board_readme.md)
- [FRDM-MCXL255](../../../_boards/frdmmcxn947/driver_examples/trdc/basic/example_board_readme.md)
- [FRDM-MCXL255](../../../_boards/frdmmcxn947t/driver_examples/trdc/basic/example_board_readme.md)
- [FRDM-MCXN947](../../../_boards/frdmmcxn947/driver_examples/trdc/basic/example_board_readme.md)
- [FRDM-MCXN947T](../../../_boards/frdmmcxn947t/driver_examples/trdc/basic/example_board_readme.md)
- [FRDM-MCXW71](../../../_boards/frdmmcxw71/driver_examples/trdc/basic/example_board_readme.md)
- [MCX-W71-EVK](../../../_boards/mcxw71evk/driver_examples/trdc/basic/example_board_readme.md)
- [KW45B41Z-EVK](../../../_boards/kw45b41zevk/driver_examples/trdc/basic/example_board_readme.md)
- [KW47-EVK](../../../_boards/kw47evk/driver_examples/trdc/basic/example_board_readme.md)
- [MCIMX93AUTO-EVK](../../../_boards/mcimx93autoevk/driver_examples/trdc/basic/example_board_readme.md)
- [MCIMX93-EVK](../../../_boards/mcimx93evk/driver_examples/trdc/basic/example_board_readme.md)
- [FRDM-IMX93W](../../../_boards/frdmimx93w/driver_examples/trdc/basic/example_board_readme.md)
- [MCIMX93-QSB](../../../_boards/mcimx93qsb/driver_examples/trdc/basic/example_board_readme.md)
- [MCX-N5XX-EVK](../../../_boards/mcxn5xxevk/driver_examples/trdc/basic/example_board_readme.md)
- [MCX-N9XX-EVK](../../../_boards/mcxn9xxevk/driver_examples/trdc/basic/example_board_readme.md)
- [MCX-W72-EVK](../../../_boards/mcxw72evk/driver_examples/trdc/basic/example_board_readme.md)
- [FRDM-MCXA174](../../../_boards/frdmmcxa174/driver_examples/trdc/basic/example_board_readme.md)
- [FRDM-MCXA344](../../../_boards/frdmmcxa344/driver_examples/trdc/basic/example_board_readme.md)
- [KW47-LOC](../../../_boards/kw47loc/driver_examples/trdc/basic/example_board_readme.md)
- [MCXW72-LOC](../../../_boards/mcxw72loc/driver_examples/trdc/basic/example_board_readme.md)
- [FRDM-MCXA266](../../../_boards/frdmmcxa266/driver_examples/trdc/basic/example_board_readme.md)
- [FRDM-MCXA366](../../../_boards/frdmmcxa366/driver_examples/trdc/basic/example_board_readme.md)
- [FRDM-MCXW72](../../../_boards/frdmmcxw72/driver_examples/trdc/basic/example_board_readme.md)
- [FRDM-MCXA577](../../../_boards/frdmmcxa577/driver_examples/trdc/basic/example_board_readme.md)
- [FRDM-MCXC162](../../../_boards/frdmmcxc162/driver_examples/trdc/basic/example_board_readme.md)
- [FRDM-KW43](../../../_boards/frdmkw43/driver_examples/trdc/basic/example_board_readme.md)
- [FRDM-MCXW70](../../../_boards/frdmmcxw70/driver_examples/trdc/basic/example_board_readme.md)
- MIMXRT2660-EVK
- [FRDM-MCXN236](../../../_boards/frdmmcxn236/driver_examples/trdc/basic/example_board_readme.md)
- [MIMXRT2660-EVK](../../../_boards/mimxrt2660evk/driver_examples/trdc/basic/example_board_readme.md)
- [FRDM-MCXA287](../../../_boards/frdmmcxa287/driver_examples/trdc/basic/example_board_readme.md)
- [MCXW70-LOC](../../../_boards/mcxw70loc/driver_examples/trdc/basic/example_board_readme.md)
- [FRDM-MCXC353](../../../_boards/frdmmcxc353/driver_examples/trdc/basic/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
