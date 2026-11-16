# iuart_interrupt_rb_transfer

## Overview
The uart_interrupt_ring_buffer example shows how to use uart driver in interrupt way with
RX ring buffer enabled:

In this example, one uart instance connect to PC through uart, the board will
send back all characters that PC send to the board.

Note: The example echo every 8 characters, so input 8 characters every time.

## Supported Boards
- [EVK-MIMX8MM](../../../_boards/evkmimx8mm/driver_examples/uart/interrupt_rb_transfer/example_board_readme.md)
- [EVK-MIMX8MN](../../../_boards/evkmimx8mn/driver_examples/uart/interrupt_rb_transfer/example_board_readme.md)
- [EVK-MIMX8MNDDR3L](../../../_boards/evkmimx8mnddr3l/driver_examples/uart/interrupt_rb_transfer/example_board_readme.md)
- [EVK-MIMX8MP](../../../_boards/evkmimx8mp/driver_examples/uart/interrupt_rb_transfer/example_board_readme.md)
- [EVK-MIMX8MQ](../../../_boards/evkmimx8mq/driver_examples/uart/interrupt_rb_transfer/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
