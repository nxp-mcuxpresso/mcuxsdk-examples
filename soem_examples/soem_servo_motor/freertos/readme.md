# soem_servo_motor_freertos

## 1. Overview

This example provides an EtherCAT servo control framework based on the Simple Open EtherCAT MainDevice (SOEM) library.

This framework consists of the abstraction layers below:
- EtherCAT servo
- CiA402 axis
- Trajectory planner

At runtime, the application initializes SOEM, discovers and maps configured EtherCAT slaves, transitions the network to OP state, and then runs a periodic control loop. In each loop cycle, the trajectory planner generates target positions, the CiA402 axis layer manages state transitions and control words, and the EtherCAT servo layer exchanges process data with each configured servo.

The default `servo[]` configuration in `soem_servo_motor.c` demonstrates multi-servo usage with mixed device definitions. You can adapt this configuration for your hardware by updating the Vendor ID, Product ID, PDO setup callback, axis count, and encoder resolution entries for each slave.

## EtherCAT servo

The EtherCAT servo layer provides a `struct servo_t` structure and basic functions to describe and initialize an EtherCAT servo device. All currently supported EtherCAT servos are located in the `servo_devices` folder.

To enable an EtherCAT servo in the application, add a new entry to the `servo[]` configuration array in `soem_servo_motor.c`, as shown below.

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
		.PO2SOconfig = hcfa_x3e_PO2SOconfig,
		.axes_num = hcfa_x3e_alex_num,
		.resolutions = {hcfa_x3e_resolution}
	}
};
```

When changing `servo[]`, also update `AXES_NUM` and `position_points` in soem_servo_motor.c:

- Set `AXES_NUM` to the sum of `.axes_num` across all entries in `servo[]`, not the number of slaves.
- Provide `AXES_NUM` target angles in each row of `position_points`, in degrees. Columns follow the order of entries in `servo[]`, then the axis order within each servo. Each row represents one trajectory point.

For example, for one NXP slave with one axis, use a single NXP entry in `servo[]` and configure:

```c
#define AXES_NUM 1

int32_t position_points[][AXES_NUM] = {
  {270}, {180}, {-180}, {0}, {45}, {45}, {270}};

struct servo_t servo[] = {{
    .slave_index = 0,
    .VendorId    = nxp_servo_VendorId,
    .period      = CYCLE_PERIOD_NS,
    .ProductId   = nxp_servo_ProductId,
    .PO2SOconfig = nxp_servo_PO2SOconfig,
    .axes_num    = nxp_servo_alex_num,
    .resolutions = {nxp_servo_resolution},
}};
```

According to `servo.c`, the EtherCAT servo layer handles runtime registration and validation for all configured servos:

- **Servo and axis registration (`servo_init`)**  
  It validates each configured `slave_index`, checks Vendor ID/Product ID against detected EtherCAT slaves, attaches `PO2SOconfig`, and builds a global `axis_list` from each servo's `axes_num`.

- **PDO object mapping (`servo_pdo_mapping`)**  
  It programs PDO mapping objects by disabling each mapping entry (`subindex 0`), writing mapped objects one by one, and then re-enabling with the mapped entry count.

- **SyncManager assignment helpers**  
  `servo_disable_SM_assignment()` clears an assignment object, and `servo_active_SM_assignment()` writes assignment entries and activates them by updating `subindex 0`.

- **Global lookup/access helpers**  
  `slave2servo()` maps an EtherCAT slave to its configured servo instance, and `servoNumber()` / `axesNumber()` report the current configured servo and axis counts.

## CiA402 axis

This layer is used to describe and initialize an axis compliant with the CiA402 profile. In addition, this layer is also responsible for controlling the CiA402 state machine.

According to `cia402.c`, this layer provides three key functions:

- **State-machine driven enable sequence (`cia402_axis_enable`)**  
  The application reads `statusword` (`0x6041`) and steps through the CiA402 transitions by writing `controlword` (`0x6040`) commands (`shutdown` → `switch on` → `enable operation`).  
  If a fault state is detected, it sends a fault reset command before re-enabling.

- **Generic PDO mapping helper (`general_pdo_mapping`)**  
  The default mapping configures:
  - RxPDO: `0x6040` (controlword), `0x607A` (target position), `0x60FF` (target velocity), `0x6060` (operation mode)
  - TxPDO: `0x6041` (statusword), `0x6064` (actual position), `0x606C` (actual velocity), `0x6061` (operation mode display)

- **Axis runtime binding (`cia402_axis_init`)**  
  Initialization reads current position by SDO, parses active PDO assignments (`0x1C12`/`0x1C13`), and binds process-data pointers for each mapped object.  
  It then initializes target position to current position and sets operation mode to CSP (`op_mode = 8`) when the mode field is available.

## Trajectory planner

This layer is responsible for generating target position sequences for the corresponding axis.

The `traj_planner/axis_nc.c` file provides a common interface for motion planners. The `axis_nc_t` context stores motion constraints (`vmax`, `accel`, `decel`), scaling, cycle period, and a queue of trajectory tasks.

The planner queue uses a ring buffer (`tp_producer`/`tp_consumer`):
- `axis_nc_MoveToPositionInTime()` enqueues a move request (target position and requested time).
- `axis_nc_set_point()` computes the setpoint each cycle and pops the task when it is finished.

Each planner profile is required to provide an initialization function and register callbacks in `axis_nc_t`:
- `tp_update()` to convert a move request into planner parameters
- `tp_set_point()` to generate the per-cycle setpoint
- `tp_isDone()` to report completion

At present, only the trapezoidal planner profile is provided.

According to `traj_planner/trapezoidal_profile.c`, the trapezoidal planner:
- Computes acceleration, constant-speed, and deceleration phases from `target_pos`, `requestTime_ms`, and the configured constraints.
- Converts physical limits to per-cycle increments using `period_ns`.
- Returns an error if the requested move is not feasible (for example, unreachable target in the requested time or peak velocity exceeding `vmax`).
- Uses the axis resolution scaling so generated points are converted back to encoder counts before being sent to the drive.

## 4. Expected output

```
Start the soem_servo FreeRTOS example...
ec_init_redundent succeeded on primary port: ENET4 secondary port: ENET0 succeeded.
ec_config_init 0
2 slaves found and configured.
ec_config_map_group IOmap:20017DB0 group:0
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
    slave 1 Outputs 20017DB0 startbit 0
  OUTPUT MAPPING
    FMMU 0
      SM2
    slave 2 Outputs 2001PING
    FMMU 1
      SM3
    Inputs 20017DC6 startbit 0
 =Slave 2, INPUT MAPPING
    FMMU 1
      SM3
    Inputs 20017DD1 startbit 0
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
