# dsp_audio_demo_bm

## Overview
The audio baremetal demo demonstrates audio processing using DSP core.
It uses the DMIC working with I2S. One channel Audio data is converted to samples in the DMIC module.
Then, the data is placed into the memory buffer. Last, it is sent to the I2S
buffer and output to the CODEC, where the audio data will be heard from lineout.

This example cannot be imported into Config Tools because the xtensa toolchain is not supported.

## Supported Boards
- [EVK-MIMXRT595](../../_boards/evkmimxrt595/dsp_examples/audio_demo_bm/example_board_readme.md)
- [EVK-MIMXRT685](../../_boards/evkmimxrt685/dsp_examples/audio_demo_bm/example_board_readme.md)
- [MIMXRT685-AUD-EVK](../../_boards/mimxrt685audevk/dsp_examples/audio_demo_bm/example_board_readme.md)
- [MIMXRT700-EVK](../../_boards/mimxrt700evk/dsp_examples/audio_demo_bm/example_board_readme.md)
- [FRDM-IMXRT700](../../_boards/frdmimxrt700/dsp_examples/audio_demo_bm/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
