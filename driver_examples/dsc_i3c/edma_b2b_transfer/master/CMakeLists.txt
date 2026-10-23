cmake_minimum_required(VERSION 3.22.0)

include(${SdkRootDirPath}/cmake/extension/mcux.cmake)

project(i3c_edma_b2b_transfer_master LANGUAGES C CXX ASM
        PROJECT_BOARD_PORT_PATH examples_int/_boards/${board}/driver_examples/i3c/edma_b2b_transfer/master)

add_compile_definitions(I3C_EDMA_USE_DSC_EDMA=1 EXAMPLE_USE_SETDASA_ASSIGN_ADDR=1)

include(${SdkRootDirPath}/CMakeLists.txt)

mcux_add_source(
    BASE_PATH ${SdkRootDirPath}
    SOURCES
        examples/driver_examples/i3c/edma_b2b_transfer/master/i3c_edma_b2b_transfer_master.c
)

mcux_add_include(
    BASE_PATH ${SdkRootDirPath}
    INCLUDES
        examples_int/_boards/${board}/driver_examples/i3c/edma_b2b_transfer/master
        examples_int/_boards/${board}/driver_examples/i3c/edma_b2b_transfer/master/${core_id}
)

include(${SdkRootDirPath}/examples_int/_boards/${board}/driver_examples/i3c/edma_b2b_transfer/master/reconfig.cmake OPTIONAL)

mcux_convert_binary(BINARY ${APPLICATION_BINARY_DIR}/${MCUX_SDK_PROJECT_NAME}.bin)
