# soem_gpio_pulse_bm

## Overview
This example demonstrates how to control an EtherCAT Digital IO subdevice based on Simple Open EtherCAT MainDevice (SOEM).

In this example, the EtherCAT devices below are required. 
- EK1100: EtherCAT Coupler 
- EL2008: EtherCAT 8-channel digital output terminal (Digital IO subdevice)

This example controls the EL2008 to output 8-channel blinking signals at the `LED_DISPLAY_PERIOD` frequency. These signals can be observed on the EL2008 LED indicators.

There are 8 LED indicators corresponding to the 8 channels. The 8 LED indicators blink when the example is running.

## Running the demo

When the demo is running, the serial port will output:

Start the soem_gpio_pulse baremetal example...
Wait for PHY link up...
ec_init_redundent succeeded on primary port: ENET4 secondary port: ENET0 succeeded.
ec_config_init 0
2 slaves found and configured.
ec_config_map_group IOmap:20018BC8 group:0
 >Slave 1, configadr 1001, state 12
 >Slave 2, configadr 1002, state 12
  SII Isize:0
  SII Osize:0
     ISIZE:0 0 OSIZE:0
  SM programming
  SII Isize:0
  SII Osize:8
    SM0 length 8
     ISIZE:0 0 OSIZE:8
  SM programming
    SM0 Type:3 StartAddr: f00 Flags:   90044
  OUTPUT MAPPING
    FMMU 0
      SM0
    slave 2 Outputs 20018BC8 startbit 0
IOmapSize 1
Slaves mapped, state to SAFE_OP.
segments : 1 : 1 0 0 0
Request operational state for all slaves
Calculated workcounter 2

## Supported Boards
- [EVKB-IMXRT1050](../../../_boards/evkbimxrt1050/soem_examples/soem_gpio_pulse/example_board_readme.md)
- [MIMXRT1060-EVKB](../../../_boards/evkbmimxrt1060/soem_examples/soem_gpio_pulse/example_board_readme.md)
- [MIMXRT1170-EVKB](../../../_boards/evkbmimxrt1170/soem_examples/soem_gpio_pulse/example_board_readme.md)
- [MIMXRT1060-EVKC](../../../_boards/evkcmimxrt1060/soem_examples/soem_gpio_pulse/example_board_readme.md)
- [FRDM-IMXRT1152](../../../_boards/frdmimxrt1152/soem_examples/soem_gpio_pulse/example_board_readme.md)
- [EVK-MIMXRT1020](../../../_boards/evkmimxrt1020/soem_examples/soem_gpio_pulse/example_board_readme.md)
- [MIMXRT1024-EVK](../../../_boards/evkmimxrt1024/soem_examples/soem_gpio_pulse/example_board_readme.md)
- [MIMXRT1040-EVK](../../../_boards/evkmimxrt1040/soem_examples/soem_gpio_pulse/example_board_readme.md)
- [EVK-MIMXRT1064](../../../_boards/evkmimxrt1064/soem_examples/soem_gpio_pulse/example_board_readme.md)
- [MIMXRT1160-EVK](../../../_boards/evkmimxrt1160/soem_examples/soem_gpio_pulse/example_board_readme.md)
- [MIMXRT1180-EVK](../../../_boards/evkmimxrt1180/soem_examples/soem_gpio_pulse/example_board_readme.md)
- [FRDM-MIMXRT1186](../../../_boards/frdmimxrt1186/soem_examples/soem_gpio_pulse/example_board_readme.md)
- [i.MX943-EVK](../../../_boards/imx943evk/soem_examples/soem_gpio_pulse/example_board_readme.md)
- [i.MX8MM-EVK](../../../_boards/evkmimx8mm/soem_examples/soem_gpio_pulse/example_board_readme.md)
- [i.MX8MP-EVK](../../../_boards/evkmimx8mp/soem_examples/soem_gpio_pulse/example_board_readme.md)
- [i.MX93-EVK](../../../_boards/mcimx93evk/soem_examples/soem_gpio_pulse/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
