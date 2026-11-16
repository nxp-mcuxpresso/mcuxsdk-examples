# dpu_1_fetch_yuv

## Overview
The DPU Fetch Yuv example shows how to use the DPU driver to enable fetch Yuv
unit and the scaler. The fetch yuv output frame size is smaller than desired
output, so the scaler units are used for the frame size convert.

If this example runs success, rectangles will move in the screen.

The DPU path is configured like this:

                                         **********************
                                         *                    *
                                         *    Frame buffer    *
                                         *                    *
                                         **********************
                                                   |
                                                   v
                                           +-----------------+   +-----------------+
                                           |                 |   |                 |
                                           |   FetchYuv0     |   |  Const Frame 0  |
                                           |                 |   |                 |
                                           +-----------------+   +-----------------+
                                                   |                      |
                                                   v                      |
                                           +-----------------+            |
                                           |                 |            |
                                           |   VScaler 4 &   |            |
                                           |   HScaler 4     |            |
                                           |                 |            |
                                           +-----------------+            |
                                                   |                      v
                                                   |             +-----------------+
                                                   |             |                 |
                                                   +------------>|   LayerBlend 1  |
                                                                 |                 |
                                                                 +-----------------+
                                                                          |
                                                                          v
                                                                 +-----------------+
                                                                 |                 |
                                                                 |    ExtDst 0     |
                                                                 |                 |
                                                                 +-----------------+
                                                                          |
                                                                          v
                                       Content Stream            +-----------------+
                                                                 |                 |
                                                                 |  FrameGen 0     |
                                                                 |                 |
                                                                 +-----------------+
                                                                          |
                                                                          v

## Supported Boards
- [IMX95LPD5EVK-19](../../../_boards/imx95lpd5evk19/driver_examples/dpu/fetch_yuv/example_board_readme.md)
- [IMX952-EVK](../../../_boards/imx952evk/driver_examples/dpu/fetch_yuv/example_board_readme.md)
- [FRDM-IMX95](../../../_boards/frdmimx95/driver_examples/dpu/fetch_yuv/example_board_readme.md)
- [frdmimx952](../../../_boards/frdmimx952/driver_examples/dpu/fetch_yuv/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
