# soem_servo_motor_bm

## 1. Overview

This example demonstrates how to use the Simple Open EtherCAT MainDevice (SOEM) library to control
EtherCAT servo drives. The application runs on bare metal without an RTOS.

## 2. EtherCAT servo

All EtherCAT servos supported currently are located on the servo_devices folder.

To add an EtherCAT servo to the application, add a new entry to the servo[] configuration array in soem_servo_motor.c, as shown below.

```
struct servo_t servo[] = {
	{
		.slave_index = 0,
		.VendorId = sv680_VendorId,
		.period = CONTROL_LOOP_NS,
		.ProductId = sv680_ProductId,
		.PO2SOconfig = sv680_PO2SOconfig,
		.axes_num = sv680_alex_num,
		.resolutions = {sv680_resolution}
	},
	{
		.slave_index = 1,
		.VendorId = hcfa_x3e_VendorId,
		.ProductId = hcfa_x3e_ProductId,
		.period = CONTROL_LOOP_NS,
		.PO2SOconfig = hcha_x3e_PO2SOconfig,
		.axes_num = hcfa_x3e_alex_num,
		.resolutions = {hcfa_x3e_resolution}
	}
};
```
## 3. Trajectory planner

The axis_nc.c file provides a common set of API interfaces for motion planners. Each planner profile is required to provide a initialization function that initializes the planner instance and registers its callback functions with the axis_nc structure.

At present, only the trapezoidal planner profile is provided.

## 4. Expected output

```
Start the soem_servo_motor baremetal example...
ec_init_redundent succeeded on primary port: ENET4 secondary port: ENET0 succeeded.
ec_config_init 0
2 slaves found and configured.
ec_config_map_group IOmap:20017B40 group:0
 >Slave 1, configadr 1001, state  2
  CoE Osize:88 Isize:88
 >Slave 2, configadr 1002, state  2
  CoE Osize:88 Isize:88
     ISIZE:88 88 OSIZE:88
  SM programming
    SM2 Type:3 StartAddr:1800 Flags:   10064
    SM3 Type:4 StartAddr:1c00 Flags:   10020
     ISIZE:88 88 OSIZE:88
  SM programming
    SM2 Type:3 StartAddr:1800 Flags:   10064
    SM3 Type:4 StartAddr:1c00 Flags:   10020
  OUTPUT MAPPING
    FMMU 0
      SM2
    slave 1 Outputs 20017B40 startbit 0
  OUTPUT MAPPING
    FMMU 0
      SM2
    slave 2 Ou
 =Slave 1, INPUT MAPPING
    FMMU 1
      SM3
    Inputs 20017B56 startbit 0
 =Slave 2, INPUT MAPPING
    FMMU 1
      SM3
    Inputs 20017B61 startbit 0
IOmapSize 44
Request operational state for all slaves
Expected WKC 6
All slaves in the OP state
Index:  0: axis0: p=43     v=-46   axis1: p=-44    v=0
Index:  0: axis0: p=37     v=-42   axis1: p=-39    v=144
Index:  0: axis0: p=30     v=-44   axis1: p=-31    v=36
Index:  0: axis0: p=24     v=-46   axis1: p=-25    v=36
Index:  0: axis0: p=18     v=-44   axis1: p=-19    v=30
Index:  0: axis0: p=12     v=-44   axis1: p=-13    v=36
Index:  0: axis0: p=5      v=-43   axis1: p=-7     v=36
Index:  0: axis0: p=0      v=18    axis1: p=-1     v=6
Index:  1: axis0: p=34     v=270   axis1: p=28     v=264
Index:  1: axis0: p=72     v=270   axis1: p=66     v=276
Index:  1: axis0: p=110    v=270   axis1: p=104    v=252
Index:  1: axis0: p=149    v=270   axis1: p=143    v=294
Index:  1: axis0: p=187    v=272   axis1: p=181    v=294
Index:  1: axis0: p=225    v=270   axis1: p=219    v=264
Index:  1: axis0: p=263    v=270   axis1: p=258    v=282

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
