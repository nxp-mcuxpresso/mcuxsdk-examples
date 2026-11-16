# gpio_input_interrupt

## Overview
The GPIO Example project is a demonstration program that uses the KSDK software to manipulate the general-purpose
outputs.
The example is supported by the set, clear, and toggle write-only registers for each port output data register. The 
example uses the software button to control/toggle the LED.

## Supported Boards
- [EVK-MCIMX7ULP](../../../_boards/evkmcimx7ulp/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-K22F](../../../_boards/frdmk22f/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-K32L2A4S](../../../_boards/frdmk32l2a4s/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-K32L2B](../../../_boards/frdmk32l2b/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-K32L3A6](../../../_boards/frdmk32l3a6/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-KE15Z](../../../_boards/frdmke15z/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-KE16Z](../../../_boards/frdmke16z/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-KE17Z](../../../_boards/frdmke17z/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-KE17Z512](../../../_boards/frdmke17z512/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-MCXA153](../../../_boards/frdmmcxa153/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-MCXA156](../../../_boards/frdmmcxa156/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-MCXA346](../../../_boards/frdmmcxa346/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-MCXC041](../../../_boards/frdmmcxc041/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-MCXC242](../../../_boards/frdmmcxc242/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-MCXC444](../../../_boards/frdmmcxc444/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-MCXE247](../../../_boards/frdmmcxe247/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-MCXN236](../../../_boards/frdmmcxn236/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-MCXN947](../../../_boards/frdmmcxn947/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-MCXN947T](../../../_boards/frdmmcxn947t/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-MCXW71](../../../_boards/frdmmcxw71/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [MCX-W71-EVK](../../../_boards/mcxw71evk/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [KW45B41Z-EVK](../../../_boards/kw45b41zevk/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [KW47-EVK](../../../_boards/kw47evk/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [MCX-N5XX-EVK](../../../_boards/mcxn5xxevk/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [MCX-N9XX-EVK](../../../_boards/mcxn9xxevk/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [MCX-W72-EVK](../../../_boards/mcxw72evk/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [MIMXRT700-EVK](../../../_boards/mimxrt700evk/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-IMXRT700](../../../_boards/frdmimxrt700/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [TWR-KM34Z50MV3](../../../_boards/twrkm34z50mv3/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [TWR-KM34Z75M](../../../_boards/twrkm34z75m/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [TWR-KM35Z75M](../../../_boards/twrkm35z75m/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-MCXL255](../../../_boards/frdmmcxl255/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-MCXA174](../../../_boards/frdmmcxa174/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-MCXA344](../../../_boards/frdmmcxa344/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [KW47-LOC](../../../_boards/kw47loc/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [MCXW72-LOC](../../../_boards/mcxw72loc/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-MCXA266](../../../_boards/frdmmcxa266/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-MCXA366](../../../_boards/frdmmcxa366/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-MCXW72](../../../_boards/frdmmcxw72/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-MCXA577](../../../_boards/frdmmcxa577/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-MCXC162](../../../_boards/frdmmcxc162/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-KW43](../../../_boards/frdmkw43/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-MCXW70](../../../_boards/frdmmcxw70/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-MCXA287](../../../_boards/frdmmcxa287/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [MIMXRT2660-EVK](../../../_boards/mimxrt2660evk/driver_examples/gpio/input_interrupt/example_board_readme.md)
- MIMXRT2660-EVK
- [MCXW70-LOC](../../../_boards/mcxw70loc/driver_examples/gpio/input_interrupt/example_board_readme.md)
- [FRDM-MCXC353](../../../_boards/frdmmcxc353/driver_examples/gpio/input_interrupt/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
