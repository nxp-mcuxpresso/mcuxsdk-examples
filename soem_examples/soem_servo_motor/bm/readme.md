# soem_servo_motor_bm

## 1. Overview

This example shows how to use the Simple Open EtherCAT MainDevice (SOEM) library to control
commercial EtherCAT servo drives. It runs bare metal (no RTOS).

| Item | Value |
|------|-------|
| Role | EtherCAT MainDevice (SOEM) |
| Environment | Bare metal |
| Ethernet port | NETC (netc0) |
| SubDevices on the segment | 2 servo drives |

Use servo drives and motors matching the device identities, axis counts and
connection order in the `servo[]` configuration in
[soem_servo_motor.c](soem_servo_motor.c). Provide suitable drive power supplies
and secure the motors before running the example.

## 2. Expected output

```
NETC EP frame loopback example start.
Starting motion task
ec_init on netc0 succeeded.
ec_config_init 0
...
2 slaves found and configured.
ec_config_map_group IOmap:20000664 group:0
>Slave 1, configadr 1001, state  2
...
SM programming
SM2 Type:3
StartAddr:1200 Flags:   10064
...
Slaves mapped, state to SAFE_OP.
Request operational state for all slaves
Calculated workcounter 6
Request operational state for all slaves
Calculated workcounter 6
Operational state reached for all slaves.
```

> **Note:** for detailed SOEM performance data, refer to the EtherCAT benchmark document.

## 3. Supported boards

| Board | Board specific readme |
|-------|-----------------------|
| EVKB-IMXRT1050 | [example_board_readme.md](../../../_boards/evkbimxrt1050/soem_examples/soem_servo_motor/example_board_readme.md) |
| MIMXRT1060-EVKB | [example_board_readme.md](../../../_boards/evkbmimxrt1060/soem_examples/soem_servo_motor/example_board_readme.md) |
| MIMXRT1170-EVKB | [example_board_readme.md](../../../_boards/evkbmimxrt1170/soem_examples/soem_servo_motor/example_board_readme.md) |
| MIMXRT1060-EVKC | [example_board_readme.md](../../../_boards/evkcmimxrt1060/soem_examples/soem_servo_motor/example_board_readme.md) |
| FRDM-IMXRT1152 | [example_board_readme.md](../../../_boards/frdmimxrt1152/soem_examples/soem_servo_motor/example_board_readme.md) |
| EVK-MIMXRT1020 | [example_board_readme.md](../../../_boards/evkmimxrt1020/soem_examples/soem_servo_motor/example_board_readme.md) |
| MIMXRT1024-EVK | [example_board_readme.md](../../../_boards/evkmimxrt1024/soem_examples/soem_servo_motor/example_board_readme.md) |
| MIMXRT1040-EVK | [example_board_readme.md](../../../_boards/evkmimxrt1040/soem_examples/soem_servo_motor/example_board_readme.md) |
| EVK-MIMXRT1064 | [example_board_readme.md](../../../_boards/evkmimxrt1064/soem_examples/soem_servo_motor/example_board_readme.md) |
| MIMXRT1160-EVK | [example_board_readme.md](../../../_boards/evkmimxrt1160/soem_examples/soem_servo_motor/example_board_readme.md) |
| MIMXRT1180-EVK | [example_board_readme.md](../../../_boards/evkmimxrt1180/soem_examples/soem_servo_motor/example_board_readme.md) |
| FRDM-MIMXRT1186 | [example_board_readme.md](../../../_boards/frdmimxrt1186/soem_examples/soem_servo_motor/example_board_readme.md) |
| i.MX943-EVK | [example_board_readme.md](../../../_boards/imx943evk/soem_examples/soem_servo_motor/example_board_readme.md) |
| i.MX8MM-EVK | [example_board_readme.md](../../../_boards/evkmimx8mm/soem_examples/soem_servo_motor/example_board_readme.md) |
| i.MX8MP-EVK | [example_board_readme.md](../../../_boards/evkmimx8mp/soem_examples/soem_servo_motor/example_board_readme.md) |
| i.MX93-EVK | [example_board_readme.md](../../../_boards/mcimx93evk/soem_examples/soem_servo_motor/example_board_readme.md) |

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
