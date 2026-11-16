# modbus_tcp_server

## Overview
This example demonstrates how to use Modbus TCP protocol to communication.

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

Modbus PDU addresses are zero-based, matching the RTU example. Input and holding
registers occupy addresses 0 through 124, coils and discrete inputs occupy
addresses 0 through 1999, and LEDs occupy addresses 0 and 1. Client tools may
display reference numbers such as 40001 or 30001; do not transmit those numbers
as PDU addresses. High addresses are rejected rather than wrapped into this map.

## Running the demo
If the test passes, serial port output:

    Initializing PHY...
    [LINK STATE] netif=0, state=down
    [LINK STATE] netif=0, state=up, speed=100M_full

    ************************************************
    Modbus TCP Server example
    ************************************************
    FOR TASK ETH Get IP address from DHCP...

    IPv4 Address : 10.91.20.33
    IPv4 Subnet mask : 255.255.255.0
    IPv4 Gateway : 10.91.20.254

Use the modbus client simulator to read holding registers(0x3) to test modbus function

## Connection lifecycle
The server supports one active TCP client at a time. If the connection is closed,
reconnect before sending further requests.

## Supported Boards

- [MIMXRT1180-EVK](../../../_boards/evkmimxrt1180/modbus_examples/tcp/modbus_server/example_board_readme.md)
- [IMX943-EVK](../../../_boards/imx943evk/modbus_examples/tcp/modbus_server/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
