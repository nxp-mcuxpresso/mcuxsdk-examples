# flexnvm_dflash

## Overview
The flexnvm_dflash example shows how to use flash driver to operate data flash:


## Running the demo
When the example runs successfully, you can see the similar information from the terminal as below.

1. For parts with FlexNVM:
~~~~~~~~~~~~
 FlexNVM DFlash example Start
 Flash is UNSECURE!
 DFlash Information: 
 Data Flash Base Address: (xx)
 Data Flash Total Size: xx KB, hex: (xx)
 Data Flash Sector Size: xx KB, hex: (xx)
 Erase a sector of Data Flash
 Successfully Erased Sector xx -> xx
 Program a buffer to a sector of Data Flash
 Successfully Programmed and Verified Location xx -> xx


 End of FlexNVM Dflash example
~~~~~~~~~~~~

2. For Some parts Without FlexNVM (such as K65FN):
~~~~~~~~~~~~
 FlexNVM DFlash example Start
 Current device doesn't support FlexNVM feature


 End of FlexNVM Dflash example
~~~~~~~~~~~~

## Supported Boards
- [FRDM-KE15Z](../../../_boards/frdmke15z/driver_examples/flash/flexnvm_dflash/example_board_readme.md)
- [FRDM-MCXE247](../../../_boards/frdmmcxe247/driver_examples/flash/flexnvm_dflash/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
