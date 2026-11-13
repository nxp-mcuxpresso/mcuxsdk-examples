<!--
Copyright 2026 NXP
SPDX-License-Identifier: BSD-3-Clause
-->

# soem_gpio_pulse on MIMXRT1160-EVK

## Hardware requirements

- MIMXRT1160-EVK board and host PC
- USB cable for the debug console
- Ethernet cables
- BECKHOFF EK1100 EtherCAT coupler x1
- BECKHOFF EL2008 digital output terminal x1
- BECKHOFF EL1018 digital input terminal x1
- Power supply for the EtherCAT SubDevices

## Board settings

The Cortex-M7 board port is shared by the bare-metal and FreeRTOS examples.
The primary interface is `ENET`; the redundant interface is `ENET_1G`, as
selected by `SOEM_PRIMARY_PORT` and `SOEM_SECONDARY_PORT` in `app.h`.

## Prepare the demo

1. Assemble and power the EK1100, EL2008 and EL1018 terminals in that order.
2. Connect the primary interface to the EK1100 input. For a redundant connection,
   connect the EtherCAT segment's return port to `ENET_1G`.
3. Follow the [shared board instructions](../../examples_shared_readme.md)
   to connect the console and load the selected Cortex-M7 application.
4. Run the application and observe the EL2008 outputs.