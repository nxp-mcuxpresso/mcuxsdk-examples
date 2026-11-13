<!--
Copyright 2026 NXP
SPDX-License-Identifier: BSD-3-Clause
-->

# Shared example settings for i.MX943-EVK

## Hardware requirements

- i.MX943-EVK board with its required power supply
- Host PC and a serial connection to the selected core's debug UART
- A board-supported application loading or debugging setup

## Debug console

For the EVK configuration, the default debug UARTs in `board.h` are:

| Core | UART |
|------|------|
| `cm33_core0` | LPUART2 |
| `cm33_core1` | LPUART8 |
| `cm7_core0` | LPUART11 |
| `cm7_core1` | LPUART12 |

Use 115200 baud, 8 data bits, no parity, one stop bit and no flow control.
UART routing depends on the board setup and the selections in `board.h`;
connect the console to the UART selected by the application.

## Prepare the demo

1. Check the example's board-specific instructions for supported cores,
   peripheral connections and additional hardware.
2. Initialize the board using the boot firmware and loading procedure for the
   selected core and memory configuration.
3. Open the selected core's serial console.
4. Load the application built for that core and memory configuration using the
   board-supported boot or debugger workflow, then start the application.