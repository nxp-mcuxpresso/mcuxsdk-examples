cmake_minimum_required(VERSION 3.22.0)

include(${SdkRootDirPath}/cmake/extension/mcux.cmake)

project(flexspi_flr_loopback LANGUAGES C CXX ASM PROJECT_BOARD_PORT_PATH ${board_root}/${board}/driver_examples/flexspi_flr/loopback)

include(${SdkRootDirPath}/CMakeLists.txt)
mcux_add_source(
    BASE_PATH ${SdkRootDirPath}
    SOURCES examples/driver_examples/flexspi_flr/loopback/spi_flr_loopback.c
            examples/driver_examples/flexspi_flr/loopback/spi_flr_loopback_ops.h
)

mcux_add_include(
    BASE_PATH ${SdkRootDirPath}
    INCLUDES ${board_root}/${board}/driver_examples/flexspi_flr/loopback
             ${board_root}/${board}/driver_examples/flexspi_flr/loopback/${core_id}
)

if(CONFIG_EXAMPLE_XSPI_FLR_LOOPBACK)
    mcux_add_source(
        BASE_PATH ${SdkRootDirPath}
        SOURCES examples/driver_examples/flexspi_flr/loopback/xspi_flr_loopback_ops.c
    )
else()
    message(FATAL_ERROR "flexspi_flr_loopback requires an XSPI leader")
endif()

mcux_convert_binary(BINARY ${APPLICATION_BINARY_DIR}/${MCUX_SDK_PROJECT_NAME}.bin)
