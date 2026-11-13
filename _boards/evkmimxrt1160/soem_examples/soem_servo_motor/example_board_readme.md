<!--
Copyright 2026 NXP
SPDX-License-Identifier: BSD-3-Clause
-->

# soem_servo_motor on MIMXRT1160-EVK

## Hardware requirements

- MIMXRT1160-EVK board and host PC
- USB cable for the debug console
- Ethernet cables
- EtherCAT servo drives and motors matching the selected application's `servo[]` configuration
- Suitable power supplies for the servo drives

## Board settings

The Cortex-M7 board port is shared by the bare-metal and FreeRTOS examples.
The primary interface is `ENET`; the redundant interface is `ENET_1G`, as
selected by `SOEM_PRIMARY_PORT` and `SOEM_SECONDARY_PORT` in `app.h`.

## Prepare the demo

1. Verify the drive identities and connection order against the application's
   `servo[]` configuration. Secure the motors before enabling motion.
2. Connect the primary interface to the first drive's EtherCAT input and connect
   the drives in sequence. For redundancy, connect the final drive's EtherCAT
   output to `ENET_1G`.
3. Follow the [shared board instructions](../../examples_shared_readme.md)
   to connect the console and load the selected Cortex-M7 application.
4. Power the drives and run the application with the motor area clear.