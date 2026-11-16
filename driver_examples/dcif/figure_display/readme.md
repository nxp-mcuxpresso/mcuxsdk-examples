# dcif_figure_display

## Overview
The figure display demo is used to show pictures on panel.
Tips:
The picture file(*.png, jpeg...) must be converted to bitmap file(binary file: xxx.bin) by using tool(such as: https://lvgl.io/tools/imageconverter). The bitmap file is loaded by uboot(running on MPU) to memory and a memory flag is set by using uboot command. The flag is used to notify Mcore to update figure.

## Supported Boards
- [IMX943-EVK](../../../_boards/imx943evk/driver_examples/dcif/dcif_examples_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
