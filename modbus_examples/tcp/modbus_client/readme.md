# modbus_tcp_client

## Overview
This example demonstrates how to use Modbus TCP protocol to control board LED light.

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

    Please input Modbus Server ip address(for example 192.168.1.2):
    Note: don't use backspace key or space key!
    Modbus Server ip: 10.91.20.33

    Initializing PHY...
    [LINK STATE] netif=0, state=down
    [LINK STATE] netif=0, state=up, speed=100M_full

    ************************************************
    Modbus TCP example
    ************************************************
    FOR TASK ETH Get IP address from DHCP...

    IPv4 Address : 10.91.20.66
    IPv4 Subnet mask : 255.255.255.0
    IPv4 Gateway : 10.91.20.254

    Enable LED1
    0 1 0 0 0 6 1 65 0 0 0 1
    Enable LED2
    0 2 0 0 0 6 1 65 0 1 0 1
    ...

Use the MIMXRT1180-EVK board as modbus Server simulator, write board LED status(0x41) to control LED light.
LED requests use user-defined function codes `0x41` (write) and `0x42` (read).

## Server address input
Enter a dotted-decimal IPv4 address containing four octets (0 through 255).
Malformed addresses, leading zeros, and `0.0.0.0` are not accepted.

## Connection and request handling
The client sends one request at a time and advances the LED sequence only after
a matching response. Modbus exceptions are reported on the console.
Connection attempts time out after 5 seconds and responses after 3 seconds.
Failed connections and timed-out requests are retried with a 1-second connection
retry interval.

## Supported Boards

- [MIMXRT1180-EVK](../../../_boards/evkmimxrt1180/modbus_examples/tcp/modbus_client/example_board_readme.md)
- [IMX943-EVK](../../../_boards/imx943evk/modbus_examples/tcp/modbus_client/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
