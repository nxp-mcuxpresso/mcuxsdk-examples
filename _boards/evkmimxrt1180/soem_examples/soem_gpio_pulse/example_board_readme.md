<!--
Copyright 2026 NXP
SPDX-License-Identifier: BSD-3-Clause
-->

# soem_gpio_pulse on MIMXRT1180-EVK

## Hardware requirements

- MIMXRT1180-EVK board and host PC
- USB cable for the debug console
- EtherCAT Digital IO subdevices

## Board settings
No special settings are required.

## Prepare the Demo

There are five Ethernet ports that can be operated as EtherCAT ports. The macros in `app.h` can be used to specify the EtherCAT ports:

```
#define SOEM_PRIMARY_PORT        NETC_EP0_PORT
#define SOEM_PRIMARY_PORT_NAME   NETC_EP0_PORT_NAME

#define SOEM_SECONDARY_PORT      NETC_SWT_PORT0
#define SOEM_SECONDARY_PORT_NAME NETC_SWT_PORT0_NAME
```

The macros `SOEM_PRIMARY_PORT` and `SOEM_PRIMARY_PORT_NAME` are used to specify EtherCAT port 0. The macros `SOEM_SECONDARY_PORT` and `SOEM_SECONDARY_PORT_NAME` are used to specify EtherCAT port 1 and enable EtherCAT cable redundancy when both macros are defined.
If EtherCAT cable redundancy is not required, use `#undef SOEM_SECONDARY_PORT` and `#undef SOEM_SECONDARY_PORT_NAME`.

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
