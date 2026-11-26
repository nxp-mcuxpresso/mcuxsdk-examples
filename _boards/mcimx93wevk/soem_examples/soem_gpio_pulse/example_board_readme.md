<!--
Copyright 2026 NXP
SPDX-License-Identifier: BSD-3-Clause
-->

# soem_gpio_pulse on MCIMC93WEVK board

## Hardware requirements

- MCIMC93WEVK board board and host PC
- USB cable for the debug console
- EtherCAT Digital IO subdevices

## Board settings
No special settings are required.

## Prepare the Demo

1.  Connect a USB cable between the host PC and the OpenSDA USB port on the target board.
2.  Power up the EtherCAT subdevices and connect them to the target board via Ethernet cables.
3.  Open a serial terminal with the following settings:
    - 115200 baud rate
    - 8 data bits
    - No parity
    - One stop bit
    - No flow control
4.  Download the program to the target board.
5.  Start the program.
