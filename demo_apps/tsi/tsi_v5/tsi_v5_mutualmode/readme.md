# tsi_v5_mutualmode

## Overview
The tsi_v5_mutualmode demo shows how to use TSI_V5 driver in mutual-cap mode:

In this example , available electrodes on FRDM-TOUCH board are used to show how to realize touch key.
1. Firstly, get the non-touch calibration results as baseline electrode counter;
2. Then, start the periodical Software-Trigger scan using polling method to detect finger touch;
3. Wait for the electrodes touched and deal with the event.

## Running the demo
When running successfully, LED will be turned on when the electrode on FRDM-TOUCH board is touched
and the LED will be turned off after the electrode is released. 
The log output in terminal shall be similar as below:
~~~~~~~~~~~~~~~~~~~~~
TSI mutual mode demo.
TSI key touched.
TSI key released.
TSI key touched.
TSI key released.
~~~~~~~~~~~~~~~~~~~~~

## Supported Boards
- [FRDM-KE15Z](../../../../_boards/frdmke15z/demo_apps/tsi_v5/tsi_v5_mutualmode/example_board_readme.md)
- [FRDM-KE16Z](../../../../_boards/frdmke16z/demo_apps/tsi_v5/tsi_v5_mutualmode/example_board_readme.md)
- [FRDM-KE17Z](../../../../_boards/frdmke17z/demo_apps/tsi_v5/tsi_v5_mutualmode/example_board_readme.md)
- [FRDM-KE17Z512](../../../../_boards/frdmke17z512/demo_apps/tsi_v5/tsi_v5_mutualmode/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
