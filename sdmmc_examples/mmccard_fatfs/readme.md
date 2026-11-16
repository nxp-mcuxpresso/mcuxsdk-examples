# mmccard_fatfs

## Overview

The MMCCARD FATFS project is a demonstration program that uses the SDK software.
Tt mounts a file system based on a MMC card then does "creat directory/read
directory/create file/write file/read file" operation. The file sdhc_config.h
has default SDHC configuration which can be adjusted to letcard driver has
different performance. The purpose of this example is to show how to use MMCCARD
driver based FATFS disk in SDK software.Note:User can use MMC plus card or
emmc(on board IC, but not recommand use emmc socket,due to high speed timing
restriction)

## Supported Boards
- [EVK-MIMXRT595](../../_boards/evkmimxrt595/sdmmc_examples/mmccard_fatfs/example_board_readme.md)
- [MIMXRT700-EVK](../../_boards/mimxrt700evk/sdmmc_examples/mmccard_fatfs/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
