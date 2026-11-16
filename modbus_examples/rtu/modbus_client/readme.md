# modbus_rtu_client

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

## Running the demo
If the test passes, serial port output:

    Modbus RTU Client Example Start!

Use the MIMXRT1180-EVK board as modbus Server simulator, write board LED status(0x41) to control LED(D6, D7) light.
LED requests use user-defined function codes `0x41` (write) and `0x42` (read).

## Supported Boards

- [MIMXRT1180-EVK](../../../_boards/evkmimxrt1180/modbus_examples/rtu/modbus_client/example_board_readme.md)
- [IMX943-EVK](../../../_boards/imx943evk/modbus_examples/rtu/modbus_client/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
