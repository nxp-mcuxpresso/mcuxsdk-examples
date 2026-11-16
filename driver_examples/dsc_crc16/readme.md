# crc16

## Overview
The CRC Example project is a demonstration program that uses the KSDK software to generate checksums
for an ASCII string. Several CRC protocols are implemented using the CRC driver API.

## Running the demo
CRC-16 Driver Example.
 test string: 123456789
 CRC-16 CCIT FALSE: 0x29b1
 1.CRC-16/KERMIT : 0x2189
 2.CRC-16/XMODEM : 0x31c3
 3.CRC-16/RIELLO : 0x63d0
 4.CRC-16/TMS37157 : 0x26b1
 5.CRC-16-MCRF4XX : 0x6f91
 6.CRC-16/AUG-CCITT : 0xe5cc
 7.CRC/CRCA : 0xbf05

## Supported Boards
- [TWR-MC56F8200](../../_boards/twrmc56f8200/driver_examples/crc16/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
