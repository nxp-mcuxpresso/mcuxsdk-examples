# flexspi_flr_loopback

## Overview
The flexspi_flr_loopback example shows how to use the on-chip SPI leader to access the on-chip SPI follower on a single board.

In this example, SPI leader reads and writes the memory served by the SPI follower and verifies the data. SPI leader also writes every follower mailbox register and waits for the follower to handle the mailbox interrupt.

## Supported Boards
- [MIMXRT2660-EVK](../../../_boards/mimxrt2660evk/driver_examples/flexspi_flr/loopback/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
