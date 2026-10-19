
cmake_minimum_required(VERSION 3.22.0)

include(${SdkRootDirPath}/cmake/extension/mcux.cmake)

project(soem_gpio_pulse_freertos LANGUAGES C CXX ASM PROJECT_BOARD_PORT_PATH ${board_root}/${board}/soem_examples/soem_gpio_pulse)

include(${SdkRootDirPath}/CMakeLists.txt)
mcux_add_source(
    BASE_PATH ${SdkRootDirPath}
    SOURCES examples/soem_examples/soem_gpio_pulse/freertos/soem_gpio_pulse.c
  #  SOURCES ${board_root}/${board}/FreeRTOSConfigBoard.h
)

mcux_add_include(
    BASE_PATH ${SdkRootDirPath}
    INCLUDES examples/soem_examples/soem_gpio_pulse/
    INCLUDES examples/soem_examples/soem_gpio_pulse/freertos
)

include(${SdkRootDirPath}/${board_root}/${board}/soem_examples/soem_gpio_pulse/reconfig.cmake OPTIONAL)
include(${SdkRootDirPath}/${board_root}/${board}/soem_examples/soem_gpio_pulse/freertos/reconfig.cmake OPTIONAL)
include(${SdkRootDirPath}/${board_root}/${board}/soem_examples/soem_gpio_pulse/freertos/${core_id}/reconfig.cmake OPTIONAL)

mcux_convert_binary(BINARY ${APPLICATION_BINARY_DIR}/${MCUX_SDK_PROJECT_NAME}.bin)