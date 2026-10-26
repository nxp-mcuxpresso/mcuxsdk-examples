# flexspi_flr_loopback

## Overview
The flexspi_flr_loopback example shows how to use the on-chip SPI leader to access the on-chip SPI follower on a single board.

In this example, SPI leader reads and writes the memory served by the SPI follower and verifies the data. SPI leader also writes every follower mailbox register and waits for the follower to handle the mailbox interrupt.

## Supported Boards
- [MIMXRT2660-EVK](../../../_boards/mimxrt2660evk/driver_examples/flexspi_flr/loopback/example_board_readme.md)
