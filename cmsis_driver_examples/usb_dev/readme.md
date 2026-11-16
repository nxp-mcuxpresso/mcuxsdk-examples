Overview
========
The usb_device_cmsis_validation example demonstrates how to use the NXP CMSIS-Driver USB Device
implementation (Driver_USBD) with the ARM CMSIS-Driver Validation framework (DV_USBD).

The example runs four basic validation tests against the USB Device driver:
- GetCapabilities - reads and checks driver capability flags
- Initialization - Initialize/Uninitialize the driver
- PowerControl - exercises power state transitions
- CheckInvalidInit - verifies that invalid initialization sequences are rejected

Test results are printed to the UART console at 115200 baud.
## Supported Boards
- [FRDM-MCXA577](../../_boards/frdmmcxa577/cmsis_driver_examples/usb_dev/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
