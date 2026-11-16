# lpadc_trigger_exception

## Overview
The lpadc_trigger_exception example demonstrates the usage of trigger exception feature.

This example involves two conversion sequences. The first works in continuous mode, triggered by software to sample
external input. The second works in one-shot mode, triggered by an onboard button to sample VDD/4. The second sequence
has a higher priority than the first, meaning that if it is triggered, the first sequence will be aborted and the
second will begin executing at a specified breakpoint.

## Supported Boards
- [FRDM-MCXA153](../../../_boards/frdmmcxa153/driver_examples/lpadc/trigger_exception/example_board_readme.md)
- [FRDM-MCXA156](../../../_boards/frdmmcxa156/driver_examples/lpadc/trigger_exception/example_board_readme.md)
- [FRDM-MCXA346](../../../_boards/frdmmcxa346/driver_examples/lpadc/trigger_exception/example_board_readme.md)
- [FRDM-MCXA174](../../../_boards/frdmmcxa174/driver_examples/lpadc/trigger_exception/example_board_readme.md)
- [FRDM-MCXA344](../../../_boards/frdmmcxa344/driver_examples/lpadc/trigger_exception/example_board_readme.md)
- [FRDM-MCXA266](../../../_boards/frdmmcxa266/driver_examples/lpadc/trigger_exception/example_board_readme.md)
- [FRDM-MCXA366](../../../_boards/frdmmcxa366/driver_examples/lpadc/trigger_exception/example_board_readme.md)
- [FRDM-MCXA577](../../../_boards/frdmmcxa577/driver_examples/lpadc/trigger_exception/example_board_readme.md)
- [FRDM-MCXC162](../../../_boards/frdmmcxc162/driver_examples/lpadc/trigger_exception/example_board_readme.md)
- [FRDM-MCXA287](../../../_boards/frdmmcxa287/driver_examples/lpadc/trigger_exception/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
