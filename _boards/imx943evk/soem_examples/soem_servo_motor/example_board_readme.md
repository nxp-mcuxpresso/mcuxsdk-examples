<!--
Copyright 2026 NXP
SPDX-License-Identifier: BSD-3-Clause
-->

# soem_servo_motor on i.MX943-EVK

## Hardware requirements

- i.MX943-EVK board and host PC
- Serial console connection and Ethernet cables
- EtherCAT servo drives and motors matching the selected application's `servo[]` configuration
- Suitable power supplies for the servo drives

## Board settings

The bare-metal example supports `cm33_core1` and `cm7_core1`.
The primary SOEM interface is named `ETH0` (`NETC_EP0_PORT`); the redundant
interface is named `ETH2` (`NETC_SWT_PORT0`). These are the software interface
names defined in `app.h`; use the board schematic to identify the connectors.

## Prepare the demo

1. Verify the drive identities and connection order against the application's
   `servo[]` configuration. Secure the motors before enabling motion.
2. Connect the primary interface to the first drive's EtherCAT input and connect
   the drives in sequence. For redundancy, connect the final drive's EtherCAT
   output to the redundant interface.
3. Follow the [shared board instructions](../../examples_shared_readme.md)
   to connect the console and load the application for the selected core.
4. Power the drives and run the application with the motor area clear.