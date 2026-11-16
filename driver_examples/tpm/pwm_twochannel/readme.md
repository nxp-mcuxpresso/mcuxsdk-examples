# tpm_pwm_twochannel

## Overview
The TPM project is a simple demonstration program of the SDK TPM driver. It sets up the TPM
hardware block to output PWM signals(24KHZ) on two TPM channels. The PWM dutycycle on both channels
is manually updated. The example sets up a TPM channel-pair to output two edge-aligned PWM signals.
On boards that have an LED connected to the TPM pins, the user will see
a change in LED brightness if user enter different values.

## Supported Boards
- [EVK9-MIMX8ULP](../../../_boards/evk9mimx8ulp/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [IMX952LPD5EVK-19](../../../_boards/imx952evk/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [IMX952LPD5EVK-15](../../../_boards/imx952evk/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [EVK-MCIMX7ULP](../../../_boards/evkmcimx7ulp/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [EVK-MIMX8ULP](../../../_boards/evkmimx8ulp/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [FRDM-K32L2A4S](../../../_boards/frdmk32l2a4s/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [FRDM-K32L2B](../../../_boards/frdmk32l2b/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [FRDM-K32L3A6](../../../_boards/frdmk32l3a6/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [FRDM-KE02Z40M](../../../_boards/frdmke02z40m/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [FRDM-MCXC041](../../../_boards/frdmmcxc041/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [FRDM-MCXC242](../../../_boards/frdmmcxc242/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [FRDM-MCXC444](../../../_boards/frdmmcxc444/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [FRDM-MCXW71](../../../_boards/frdmmcxw71/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [MCX-W71-EVK](../../../_boards/mcxw71evk/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [IMX95LPD5EVK-19](../../../_boards/imx95lpd5evk19/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [FRDM-IMX95](../../../_boards/frdmimx95/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [FRDM-IMX952](../../../_boards/frdmimx952/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [FRDM-IMX937](../../../_boards/frdmimx937/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [KW45B41Z-EVK](../../../_boards/kw45b41zevk/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [KW47-EVK](../../../_boards/kw47evk/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [MCIMX93AUTO-EVK](../../../_boards/mcimx93autoevk/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [MCIMX93-EVK](../../../_boards/mcimx93evk/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [FRDM-IMX93W](../../../_boards/frdmimx93w/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [MCIMX93-QSB](../../../_boards/mcimx93qsb/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [MCX-W72-EVK](../../../_boards/mcxw72evk/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [KW47-LOC](../../../_boards/kw47loc/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [MCXW72-LOC](../../../_boards/mcxw72loc/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [FRDM-MCXW72](../../../_boards/frdmmcxw72/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [FRDM-KW43](../../../_boards/frdmkw43/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [KW43-LOC](../../../_boards/kw43loc/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [FRDM-MCXW70](../../../_boards/frdmmcxw70/driver_examples/tpm/pwm_twochannel/example_board_readme.md)
- [MCXW70-LOC](../../../_boards/mcxw70loc/driver_examples/tpm/pwm_twochannel/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
