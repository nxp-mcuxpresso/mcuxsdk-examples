# freqme_interrupt

## Overview
The freqme_interrupt is a demonstration program of the SDK LPC_FREQME driver's features.  
The example demostrates the usage of frequency-measurement operating mode and pulse-width measurement operating mode.  

In frequency measurement mode, the reference clock source is fixed. Users can select target clock source and input
reference clock scaling factor, then after a while, the frequency of target clock source will be printed to the
terminal. To measure the frequency with a high degree of accuracy, the frequency of target clock is better less than
that of the reference clock.  

In pulse width measurement mode, the reference clock source is fixed. Users can select target clock source and pulse
polarity, then after a while, the high or low period of reference clock will be printed to the terminal.   

FREQME uses the known high or low period of the reference clock as a measurement window.  
During this window, it counts the number of pulses from the target clock.  
By combining the known duration of the reference clock's high or low period with the counted target pulses, the target clock frequency can be calculated.  
If the reference clock has a high period of 1 ms and 1000 target pulses occur during that time, the target frequency is 1 MHz.  

To measure the pulse period with a high degree of accuracy, the frequency of reference clock is better less than that of target clock.

## Supported Boards
- [FRDM-MCXA153](../../_boards/frdmmcxa153/driver_examples/freqme/example_board_readme.md)
- [FRDM-MCXA156](../../_boards/frdmmcxa156/driver_examples/freqme/example_board_readme.md)
- [FRDM-MCXA346](../../_boards/frdmmcxa346/driver_examples/freqme/example_board_readme.md)
- [FRDM-MCXL255](../../_boards/frdmmcxl255/driver_examples/freqme/example_board_readme.md)
- [FRDM-MCXN236](../../_boards/frdmmcxn236/driver_examples/freqme/example_board_readme.md)
- [FRDM-MCXN947](../../_boards/frdmmcxn947/driver_examples/freqme/example_board_readme.md)
- [FRDM-MCXN947T](../../_boards/frdmmcxn947t/driver_examples/freqme/example_board_readme.md)
- [LPCXpresso55S36](../../_boards/lpcxpresso55s36/driver_examples/freqme/example_board_readme.md)
- [MCX-N5XX-EVK](../../_boards/mcxn5xxevk/driver_examples/freqme/example_board_readme.md)
- [MCX-N9XX-EVK](../../_boards/mcxn9xxevk/driver_examples/freqme/example_board_readme.md)
- [MIMXRT700-EVK](../../_boards/mimxrt700evk/driver_examples/freqme/example_board_readme.md)
- [FRDM-IMXRT700](../../_boards/frdmimxrt700/driver_examples/freqme/example_board_readme.md)
- [FRDM-MCXA174](../../_boards/frdmmcxa174/driver_examples/freqme/example_board_readme.md)
- [FRDM-MCXA344](../../_boards/frdmmcxa344/driver_examples/freqme/example_board_readme.md)
- [FRDM-MCXA266](../../_boards/frdmmcxa266/driver_examples/freqme/example_board_readme.md)
- [FRDM-MCXA366](../../_boards/frdmmcxa366/driver_examples/freqme/example_board_readme.md)
- [FRDM-MCXA577](../../_boards/frdmmcxa577/driver_examples/freqme/example_board_readme.md)
- [FRDM-MCXC162](../../_boards/frdmmcxc162/driver_examples/freqme/example_board_readme.md)
- [FRDM-MCXA287](../../_boards/frdmmcxa287/driver_examples/freqme/example_board_readme.md)
- [MIMXRT2660-EVK](../../_boards/mimxrt2660evk/driver_examples/freqme/example_board_readme.md)
- [FRDM-MCXC353](../../_boards/frdmmcxc353/driver_examples/freqme/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
