# modbus_rtu_server

## Overview
This example demonstrates how to use Modbus RTU protocol to communication.

FreeModbus supports bellow feature:
  - Read coil(0x01)
  - Read discrete inputs(0x02)
  - Read holding registers(0x03)
  - Read input registers(0x04)
  - Write single coil(0x05)
  - Write single holding register(0x06)
  - Write board LED status(0x41, user-defined)
  - Read board LED status(0x42, user-defined)
  - Write multiple coils(0x0f)
  - Write multiple holding registers(0x10)

## Register addressing
LED requests use user-defined function codes `0x41` (write) and `0x42` (read).
LED values are 16-bit big-endian `0` (GPIO low) or `1` (GPIO high); other values
return an illegal-data-value exception without changing any LED. The startup
GPIO levels are zero.

Modbus PDU addresses are zero-based. Input and holding registers occupy addresses
0 through 9 in this RTU example, and LEDs occupy addresses 0 and 1. A client tool
may display the first holding register as 40001 or the first input register as
30001, but the transmitted address is 0, not 40000 or 30000.

## Running the demo
If the test passes, serial port output:

    Modbus RTU Server Example Start!

Use the modbus client simulator to read holding registers(0x3) to test modbus function

## Supported Boards

- [MIMXRT1180-EVK](../../../_boards/evkmimxrt1180/modbus_examples/rtu/modbus_server/example_board_readme.md)
- [IMX943-EVK](../../../_boards/imx943evk/modbus_examples/rtu/modbus_server/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
