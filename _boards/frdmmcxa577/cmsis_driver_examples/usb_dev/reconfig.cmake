mcux_add_macro(
  CC "SDK_DEBUGCONSOLE=0"
)

mcux_add_include(
  BASE_PATH "${SdkRootDirPath}"
  INCLUDES
    "${board_root}/${board}/cmsis_driver_examples/usb_dev"
    "arch/arm/CMSIS/Driver/Include"
    "middleware/usb/include"
)

mcux_add_iar_configuration(
  CC "--diag_suppress=Pe186"
)

mcux_add_source(
  BASE_PATH ${SdkRootDirPath}
  CONFIG True
  PREINCLUDE TRUE
  SOURCES
    "${board_root}/${board}/cmsis_driver_examples/usb_dev/RTE_Components.h"
)

mcux_add_source(
  BASE_PATH "${SdkRootDirPath}"
  SOURCES
    "${board_root}/${board}/cmsis_driver_examples/usb_dev/hardware_init.c"
    "${board_root}/${board}/cmsis_driver_examples/usb_dev/DV_USBD_Config.h"
)
