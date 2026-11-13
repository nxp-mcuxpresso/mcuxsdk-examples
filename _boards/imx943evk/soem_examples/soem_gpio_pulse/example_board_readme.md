<!--
Copyright 2026 NXP
SPDX-License-Identifier: BSD-3-Clause
-->

# soem_gpio_pulse on i.MX943-EVK

## Hardware requirements

- i.MX943-EVK board and host PC
- Serial console connection and Ethernet cables
- BECKHOFF EK1100 EtherCAT coupler x1
- BECKHOFF EL2008 digital output terminal x1
- BECKHOFF EL1018 digital input terminal x1
- Power supply for the EtherCAT SubDevices

## Board settings

The bare-metal example supports `cm33_core1` and `cm7_core1`.
The primary SOEM interface is named `ETH0` (`NETC_EP0_PORT`); the redundant
interface is named `ETH2` (`NETC_SWT_PORT0`). These are the software interface
names defined in `app.h`; use the board schematic to identify the connectors.

## Prepare the demo

1. Assemble and power the EK1100, EL2008 and EL1018 terminals in that order.
2. Connect the primary interface to the EK1100 input. For a redundant connection,
   connect the EtherCAT segment's return port to the redundant interface.
3. Follow the [shared board instructions](../../examples_shared_readme.md)
   to connect the console and load the application for the selected core.
4. Run the application and observe the EL2008 outputs.