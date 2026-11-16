# lpuart_hardware_flow_control

## Overview
The lpuart_hardware_flow_control Example project is to demonstrate usage of the hardware flow control function.
This example will send data to itself(loopback), and hardware flow control will be enabled in the example.
The CTS(clear-to-send) pin is for transmiter to check if receiver is ready, if the CTS pin is assert, transmiter start
to send data. The RTS(request-to-send) is a pin for receiver to inform the transmiter if receiver is ready to receive
data. So, please connect RTS to CTS pin directly.

## Supported Boards
- [EVKB-IMXRT1050](../../../_boards/evkbimxrt1050/driver_examples/lpuart/hardware_flow_control/example_board_readme.md)
- [MIMXRT1060-EVKB](../../../_boards/evkbmimxrt1060/driver_examples/lpuart/hardware_flow_control/example_board_readme.md)
- [MIMXRT1060-EVKC](../../../_boards/evkcmimxrt1060/driver_examples/lpuart/hardware_flow_control/example_board_readme.md)
- [EVK-MIMXRT1015](../../../_boards/evkmimxrt1015/driver_examples/lpuart/hardware_flow_control/example_board_readme.md)
- [EVK-MIMXRT1020](../../../_boards/evkmimxrt1020/driver_examples/lpuart/hardware_flow_control/example_board_readme.md)
- [MIMXRT1024-EVK](../../../_boards/evkmimxrt1024/driver_examples/lpuart/hardware_flow_control/example_board_readme.md)
- [MIMXRT1040-EVK](../../../_boards/evkmimxrt1040/driver_examples/lpuart/hardware_flow_control/example_board_readme.md)
- [EVK-MIMXRT1064](../../../_boards/evkmimxrt1064/driver_examples/lpuart/hardware_flow_control/example_board_readme.md)
- [FRDM-MCXW71](../../../_boards/frdmmcxw71/driver_examples/lpuart/hardware_flow_control/example_board_readme.md)
- [MCX-W71-EVK](../../../_boards/mcxw71evk/driver_examples/lpuart/hardware_flow_control/example_board_readme.md)
- [KW45B41Z-EVK](../../../_boards/kw45b41zevk/driver_examples/lpuart/hardware_flow_control/example_board_readme.md)
- [KW47-EVK](../../../_boards/kw47evk/driver_examples/lpuart/hardware_flow_control/example_board_readme.md)
- [MCX-W72-EVK](../../../_boards/mcxw72evk/driver_examples/lpuart/hardware_flow_control/example_board_readme.md)
- [MIMXRT700-EVK](../../../_boards/mimxrt700evk/driver_examples/lpuart/hardware_flow_control/example_board_readme.md)
- [KW47-LOC](../../../_boards/kw47loc/driver_examples/lpuart/hardware_flow_control/example_board_readme.md)
- [MCXW72-LOC](../../../_boards/mcxw72loc/driver_examples/lpuart/hardware_flow_control/example_board_readme.md)
- [FRDM-MCXW72](../../../_boards/frdmmcxw72/driver_examples/lpuart/hardware_flow_control/example_board_readme.md)
- [FRDM-KW43](../../../_boards/frdmkw43/driver_examples/lpuart/hardware_flow_control/example_board_readme.md)
- [FRDM-MCXW70](../../../_boards/frdmmcxw70/driver_examples/lpuart/hardware_flow_control/example_board_readme.md)
- [MCXW70-LOC](../../../_boards/mcxw70loc/driver_examples/lpuart/hardware_flow_control/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
