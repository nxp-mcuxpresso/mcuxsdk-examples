# soem_servo_motor_freertos

## 1. Overview

This example shows how to use the Simple Open EtherCAT MainDevice (SOEM) library to control
commercial EtherCAT servo drives. It runs on FreeRTOS.

| Item | Value |
|------|-------|
| Role | EtherCAT MainDevice (SOEM) |
| Environment | FreeRTOS |
| Ethernet port | NETC (netc0) |
| SubDevices on the segment | 2 |

Use servo drives and motors matching the device identities, axis counts and
connection order in the `servo[]` configuration in
[soem_servo_motor.c](soem_servo_motor.c). Provide suitable drive power supplies
and secure the motors before running the example.

## 2. Expected result

If the test passes, the motor starts to rotate.

## 3. Expected output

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

## 4. Supported boards

| Board | Board specific readme |
|-------|-----------------------|
| MIMXRT1180-EVK | [example_board_readme.md](../../../_boards/evkmimxrt1180/soem_examples/soem_servo_motor/example_board_readme.md) |
| FRDM-MIMXRT1186 | [example_board_readme.md](../../../_boards/frdmimxrt1186/soem_examples/soem_servo_motor/example_board_readme.md) |
| i.MX943-EVK | [example_board_readme.md](../../../_boards/imx943evk/soem_examples/soem_servo_motor/example_board_readme.md) |
