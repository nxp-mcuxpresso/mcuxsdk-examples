# lpc_bod

## Overview
The bod example shows how to use LPC BOD(Brown-out detector) in the simplest way.
To run this example, user should remove the jumper for the power source selector,
and connect the adjustable input voltage to the MCU's Vin pin.
If the input voltage of the Vin pin is lower than the threshold voltage, the BOD interrupt
will be asserted.

## Supported Boards
- [LPCXpresso51U68](../../_boards/lpcxpresso51u68/driver_examples/bod/example_board_readme.md)
- [LPCXpresso54628](../../_boards/lpcxpresso54628/driver_examples/bod/example_board_readme.md)
- [LPCXpresso54S018](../../_boards/lpcxpresso54s018/driver_examples/bod/example_board_readme.md)
- [LPCXpresso54S018M](../../_boards/lpcxpresso54s018m/driver_examples/bod/example_board_readme.md)
- [LPCXpresso55S06](../../_boards/lpcxpresso55s06/driver_examples/bod/example_board_readme.md)
- [LPCXpresso55S16](../../_boards/lpcxpresso55s16/driver_examples/bod/example_board_readme.md)
- [LPCXpresso55S28](../../_boards/lpcxpresso55s28/driver_examples/bod/example_board_readme.md)
- [LPCXpresso55S69](../../_boards/lpcxpresso55s69/driver_examples/bod/example_board_readme.md)
- [LPCXpresso802](../../_boards/lpcxpresso802/driver_examples/bod/example_board_readme.md)
- [LPCXpresso804](../../_boards/lpcxpresso804/driver_examples/bod/example_board_readme.md)
- [LPCXpresso845MAX](../../_boards/lpcxpresso845max/driver_examples/bod/example_board_readme.md)
- [LPCXpresso860MAX](../../_boards/lpcxpresso860max/driver_examples/bod/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
