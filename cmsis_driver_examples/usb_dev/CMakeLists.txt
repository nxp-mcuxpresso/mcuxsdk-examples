# Copyright 2026 NXP
#
# SPDX-License-Identifier: BSD-3-Clause

cmake_minimum_required(VERSION 3.22.0)

include("${SdkRootDirPath}/cmake/extension/mcux.cmake")

project(
  usb_device_cmsis_validation
  LANGUAGES
    "ASM"
    "C"
    "CXX"
  PROJECT_BOARD_PORT_PATH "${board_root}/${board}/cmsis_driver_examples/usb_dev"
)

include("${SdkRootDirPath}/CMakeLists.txt")

mcux_add_include(
  BASE_PATH "${SdkRootDirPath}"
  INCLUDES "examples/cmsis_driver_examples/usb_dev"
)

mcux_add_source(
  BASE_PATH "${SdkRootDirPath}"
  SOURCES
    "examples/cmsis_driver_examples/usb_dev/cmsis_dev_validation.c"
)

mcux_add_source(
  BASE_PATH "${SdkRootDirPath}"
  SOURCES
    "examples/cmsis_driver_examples/usb_dev/cmsis_dv_source/cmsis_dv.c"
    "examples/cmsis_driver_examples/usb_dev/cmsis_dv_source/DV_Framework.c"
    "examples/cmsis_driver_examples/usb_dev/cmsis_dv_source/DV_Report.c"
    "examples/cmsis_driver_examples/usb_dev/cmsis_dv_source/DV_USBD.c"
    "examples/cmsis_driver_examples/usb_dev/cmsis_dv_source/include/cmsis_dv.h"
    "examples/cmsis_driver_examples/usb_dev/cmsis_dv_source/include/DV_Framework.h"
    "examples/cmsis_driver_examples/usb_dev/cmsis_dv_source/include/DV_Report.h"
    "examples/cmsis_driver_examples/usb_dev/cmsis_dv_source/include/DV_Typedefs.h"
)

mcux_add_include(
  BASE_PATH "${SdkRootDirPath}"
  INCLUDES "examples/cmsis_driver_examples/usb_dev/cmsis_dv_source/include"
)

include("${SdkRootDirPath}/${board_root}/${board}/cmsis_driver_examples/usb_dev/reconfig.cmake" OPTIONAL)
