<!--
Copyright 2026 NXP
SPDX-License-Identifier: BSD-3-Clause
-->

# soem_gpio_pulse on MIMXRT1170-EVKB

## Hardware requirements

- MIMXRT1170-EVKB board and host PC
- USB cable for the debug console
- EtherCAT Digital IO subdevices

## Board settings
On the MIMXRT1170-EVKB REV C board, `GPIO_AD_32` is muxed between `SD1_CD_B` and `ENET_MDC`. If resistors `R1926` and `R136` are populated, `GPIO_AD_32` is connected to `SD1_CD_B`; when an SD card is inserted, ENET cannot access the PHY.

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