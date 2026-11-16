# cdog

## Overview
The CWT Example project is a demonstration program that uses the KSDK software to set up secure counter and instruction timer.
Then tests several times the expected value with value in secure counter. After that miscompare fault is intentionally generated
by comparing secure counter with wrong value. At the end application let the instruction timer reach zero and generate another timeout fault.

## Running the demo
When the demo runs successfully, the terminal displays similar information like the following:
~~~~~~~~~~~~~~~~~~

CDOG Peripheral Driver Example

CDOG IRQ Reached
* Miscompare fault occured *

instruction timer:   fffc5
instruction timer:   c615e
instruction timer:   8c34e
instruction timer:   5251a
instruction timer:   18703
CDOG IRQ Reached
* Timeout fault occured *

End of example

~~~~~~~~~~~~~~~~~~

Note:
To keep the program running correctly, it is recommended to perform a power on reset (POR) after loading the application.
SW reset does not clear pending fault flags.

## Supported Boards
- [MIMXRT1170-EVKB](../../_boards/evkbmimxrt1170/driver_examples/cdog/example_board_readme.md)
- [MIMXRT1160-EVK](../../_boards/evkmimxrt1160/driver_examples/cdog/example_board_readme.md)
- [FRDM-IMXRT1152](../../_boards/frdmimxrt1152/driver_examples/cdog/example_board_readme.md)
- [FRDM-MCXA153](../../_boards/frdmmcxa153/driver_examples/cdog/example_board_readme.md)
- [FRDM-MCXA156](../../_boards/frdmmcxa156/driver_examples/cdog/example_board_readme.md)
- [FRDM-MCXA346](../../_boards/frdmmcxa346/driver_examples/cdog/example_board_readme.md)
- [FRDM-MCXL255](../../_boards/frdmmcxl255/driver_examples/cdog/example_board_readme.md)
- [FRDM-MCXN236](../../_boards/frdmmcxn236/driver_examples/cdog/example_board_readme.md)
- [FRDM-MCXN947](../../_boards/frdmmcxn947/driver_examples/cdog/example_board_readme.md)
- [FRDM-MCXN947T](../../_boards/frdmmcxn947t/driver_examples/cdog/example_board_readme.md)
- [FRDM-MCXW23](../../_boards/frdmmcxw23/driver_examples/cdog/example_board_readme.md)
- [FRDM-RW612](../../_boards/frdmrw612/driver_examples/cdog/example_board_readme.md)
- [FRDM-RW610FML](../../_boards/frdmrw610fml/driver_examples/cdog/example_board_readme.md)
- [LPCXpresso55S06](../../_boards/lpcxpresso55s06/driver_examples/cdog/example_board_readme.md)
- [LPCXpresso55S16](../../_boards/lpcxpresso55s16/driver_examples/cdog/example_board_readme.md)
- [LPCXpresso55S36](../../_boards/lpcxpresso55s36/driver_examples/cdog/example_board_readme.md)
- [MCX-N5XX-EVK](../../_boards/mcxn5xxevk/driver_examples/cdog/example_board_readme.md)
- [MCX-N9XX-EVK](../../_boards/mcxn9xxevk/driver_examples/cdog/example_board_readme.md)
- [MIMXRT700-EVK](../../_boards/mimxrt700evk/driver_examples/cdog/example_board_readme.md)
- [FRDM-IMXRT700](../../_boards/frdmimxrt700/driver_examples/cdog/example_board_readme.md)
- [RD-RW612-BGA](../../_boards/rdrw612bga/driver_examples/cdog/example_board_readme.md)
- [MCXW23-EVK](../../_boards/mcxw23evk/driver_examples/cdog/example_board_readme.md)
- [FRDM-MCXA174](../../_boards/frdmmcxa174/driver_examples/cdog/example_board_readme.md)
- [FRDM-MCXA344](../../_boards/frdmmcxa344/driver_examples/cdog/example_board_readme.md)
- [FRDM-MCXA266](../../_boards/frdmmcxa266/driver_examples/cdog/example_board_readme.md)
- [FRDM-MCXA366](../../_boards/frdmmcxa366/driver_examples/cdog/example_board_readme.md)
- [FRDM-MCXA577](../../_boards/frdmmcxa577/driver_examples/cdog/example_board_readme.md)
- [FRDM-KW43](../../_boards/frdmkw43/driver_examples/cdog/example_board_readme.md)
- [FRDM-MCXW70](../../_boards/frdmmcxw70/driver_examples/cdog/example_board_readme.md)
- [FRDM-MCXA287](../../_boards/frdmmcxa287/driver_examples/cdog/example_board_readme.md)
- [MCXW70-LOC](../../_boards/mcxw70loc/driver_examples/cdog/example_board_readme.md)
- [IMXRTL345MB](../../_boards/imxrtl345mb/driver_examples/cdog/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
