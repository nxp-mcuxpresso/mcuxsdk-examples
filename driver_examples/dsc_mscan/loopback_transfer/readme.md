# dsc_mscan_loopback_transfer

## Overview
The mscan_loopback example shows how to use the loopback test mode to debug your CAN Bus design:

To demonstrates this example, only one board is needed. The example will config one MSCAN Message
Buffer to Rx Message Buffer and the other MSCAN Message Buffer to Tx Message Buffer with same ID.
After that, the example will send a CAN Message from the Tx Message Buffer to the Rx Message Buffer
through internal loopback interconnect and print out the Message payload to terminal.

## Supported Boards
- [TWR-MC56F8200](../../../_boards/twrmc56f8200/driver_examples/mscan/loopback_transfer/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
