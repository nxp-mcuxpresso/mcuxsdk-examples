# lpit_chained_channel

## Overview
The LPIT chained_channel project is a simple example of the SDK LPIT driver. It sets up the LPIT
hardware block to trigger a periodic interrupt after every 1 second in the channel No.0, the channel
No.1 chained with channel No.0, if LPIT contain more than two channels, the channel No.2 chained with
channel No.1....the channel No.N chained with Channel No.N-1.
Chaining the timer channel causes them to work in a 'nested loop' manner thereby leading to an effective
timeout value up to TVALn � ((TVALn-1) + 1) at channel No.N. The timer counts down for 5 (TVALn + 1) timer
cycles until the timer reaches 0, then the timer generates an interrupt and loads the Timer Value register
(TVALn) value again. The example sets the timer period of the channel to 5 by using the API LPIT_SetTimerPeriod().
When the LPIT interrupt is triggered a message a printed on the serial terminal.

## Supported Boards
- [FRDM-K32L2A4S](../../../_boards/frdmk32l2a4s/driver_examples/lpit/chained_channel/example_board_readme.md)
- [IMX952LPD5EVK-19](../../../_boards/imx952evk/driver_examples/lpit/chained_channel/example_board_readme.md)
- [IMX952LPD5EVK-15](../../../_boards/imx952evk/driver_examples/lpit/chained_channel/example_board_readme.md)
- [FRDM-K32L3A6](../../../_boards/frdmk32l3a6/driver_examples/lpit/chained_channel/example_board_readme.md)
- [FRDM-KE15Z](../../../_boards/frdmke15z/driver_examples/lpit/chained_channel/example_board_readme.md)
- [FRDM-KE16Z](../../../_boards/frdmke16z/driver_examples/lpit/chained_channel/example_board_readme.md)
- [FRDM-KE17Z](../../../_boards/frdmke17z/driver_examples/lpit/chained_channel/example_board_readme.md)
- [FRDM-KE17Z512](../../../_boards/frdmke17z512/driver_examples/lpit/chained_channel/example_board_readme.md)
- [FRDM-MCXE247](../../../_boards/frdmmcxe247/driver_examples/lpit/chained_channel/example_board_readme.md)
- [FRDM-MCXW71](../../../_boards/frdmmcxw71/driver_examples/lpit/chained_channel/example_board_readme.md)
- [MCX-W71-EVK](../../../_boards/mcxw71evk/driver_examples/lpit/chained_channel/example_board_readme.md)
- [IMX95LPD5EVK-19](../../../_boards/imx95lpd5evk19/driver_examples/lpit/chained_channel/example_board_readme.md)
- [FRDM-IMX95](../../../_boards/frdmimx95/driver_examples/lpit/chained_channel/example_board_readme.md)
- [FRDM-IMX952](../../../_boards/frdmimx952/driver_examples/lpit/chained_channel/example_board_readme.md)
- [FRDM-IMX937](../../../_boards/frdmimx937/driver_examples/lpit/chained_channel/example_board_readme.md)
- [KW45B41Z-EVK](../../../_boards/kw45b41zevk/driver_examples/lpit/chained_channel/example_board_readme.md)
- [KW47-EVK](../../../_boards/kw47evk/driver_examples/lpit/chained_channel/example_board_readme.md)
- [MCIMX93AUTO-EVK](../../../_boards/mcimx93autoevk/driver_examples/lpit/chained_channel/example_board_readme.md)
- [MCIMX93-EVK](../../../_boards/mcimx93evk/driver_examples/lpit/chained_channel/example_board_readme.md)
- [FRDM-IMX93W](../../../_boards/frdmimx93w/driver_examples/lpit/chained_channel/example_board_readme.md)
- [MCIMX93-QSB](../../../_boards/mcimx93qsb/driver_examples/lpit/chained_channel/example_board_readme.md)
- [IMX943-EVK](../../../_boards/imx943evk/driver_examples/lpit/chained_channel/example_board_readme.md)
- [MCX-W72-EVK](../../../_boards/mcxw72evk/driver_examples/lpit/chained_channel/example_board_readme.md)
- [KW47-LOC](../../../_boards/kw47loc/driver_examples/lpit/chained_channel/example_board_readme.md)
- [MCXW72-LOC](../../../_boards/mcxw72loc/driver_examples/lpit/chained_channel/example_board_readme.md)
- [FRDM-MCXW72](../../../_boards/frdmmcxw72/driver_examples/lpit/chained_channel/example_board_readme.md)
- [FRDM-KW43](../../../_boards/frdmkw43/driver_examples/lpit/chained_channel/example_board_readme.md)
- [FRDM-MCXW70](../../../_boards/frdmmcxw70/driver_examples/lpit/chained_channel/example_board_readme.md)
- [MCXW70-LOC](../../../_boards/mcxw70loc/driver_examples/lpit/chained_channel/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
