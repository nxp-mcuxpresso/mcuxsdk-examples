# trdc_flw

## Overview
The trdc flw example shows how to use the trdc flash logical window funtion.

In this example, flash logical window is configured and enabled. First memory
outside the window is touched and the hardfault occurs, then enlarge the window
size to make the access legal. Next the data mapping between the physical address
and programmable flash address is checked.

## Supported Boards
- [FRDM-MCXW71](../../../_boards/frdmmcxw71/driver_examples/trdc/flw/example_board_readme.md)
- [MCX-W71-EVK](../../../_boards/mcxw71evk/driver_examples/trdc/flw/example_board_readme.md)
- [KW45B41Z-EVK](../../../_boards/kw45b41zevk/driver_examples/trdc/flw/example_board_readme.md)
- [KW47-EVK](../../../_boards/kw47evk/driver_examples/trdc/flw/example_board_readme.md)
- [MCX-W72-EVK](../../../_boards/mcxw72evk/driver_examples/trdc/flw/example_board_readme.md)
- [KW47-LOC](../../../_boards/kw47loc/driver_examples/trdc/flw/example_board_readme.md)
- [MCXW72-LOC](../../../_boards/mcxw72loc/driver_examples/trdc/flw/example_board_readme.md)
- [FRDM-MCXW72](../../../_boards/frdmmcxw72/driver_examples/trdc/flw/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
