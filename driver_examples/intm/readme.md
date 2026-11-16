# intm

## Overview

The INTM project is a simple demonstration of the SDK INTM driver.
The role of INTM is to monitor the interrupt response. The main monitoring is whether the interrupt has timed out from 
the request to the response. Up to 4 interrupts can be monitored simultaneously.
This example is to detect the key interrupt, verify the function of INTM by delaying the time from the trigger to 
the response of the key interrupt, and confirm the interrupt timeout by the flag bit one.

## Supported Boards
- [FRDM-MCXN236](../../_boards/frdmmcxn236/driver_examples/intm/example_board_readme.md)
- [FRDM-MCXN947](../../_boards/frdmmcxn947/driver_examples/intm/example_board_readme.md)
- [FRDM-MCXN947T](../../_boards/frdmmcxn947t/driver_examples/intm/example_board_readme.md)
- [MCX-N5XX-EVK](../../_boards/mcxn5xxevk/driver_examples/intm/example_board_readme.md)
- [MCX-N9XX-EVK](../../_boards/mcxn9xxevk/driver_examples/intm/example_board_readme.md)
- [FRDM-MCXE31B](../../_boards/frdmmcxe31b/driver_examples/intm/example_board_readme.md)
- [FRDM-MCXE32B](../../_boards/frdmmcxe32b/driver_examples/intm/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
