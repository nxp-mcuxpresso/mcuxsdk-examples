# dsp_mu_interrupt

## Overview
The dsp_mu_interrupt demo application demonstrates starting DSP core with DSP image.

In this example:
1. M33 core send message to DSP in interrupt mode via MU module.
2. DSP send message back to M33 core in interrupt mode.
3. M33 core receive message sent from DSP in interrupt mode.

This example cannot be imported into Config Tools because the xtensa toolchain is not supported.

## Supported Boards
- [MIMXRT700-EVK](../../_boards/mimxrt700evk/dsp_examples/mu_interrupt/example_board_readme.md)
- [FRDM-IMXRT700](../../_boards/frdmimxrt700/dsp_examples/mu_interrupt/example_board_readme.md)
- [EVK-MIMXRT685](../../_boards/evkmimxrt685/dsp_examples/mu_interrupt/example_board_readme.md)
- [MIMXRT685-AUD-EVK](../../_boards/mimxrt685audevk/dsp_examples/mu_interrupt/example_board_readme.md)
- [EVK9-MIMX8ULP](../../_boards/evk9mimx8ulp/dsp_examples/mu_interrupt/example_board_readme.md)
- [EVK-MIMXRT595](../../_boards/evkmimxrt595/dsp_examples/mu_interrupt/example_board_readme.md)
- [EVK-MIMX8ULP](../../_boards/evkmimx8ulp/dsp_examples/mu_interrupt/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
