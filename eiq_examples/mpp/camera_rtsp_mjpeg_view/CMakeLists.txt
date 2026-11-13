cmake_minimum_required(VERSION 3.22.0)

include(${SdkRootDirPath}/cmake/extension/mcux.cmake)

project(camera_rtsp_mjpeg_view LANGUAGES C CXX ASM PROJECT_BOARD_PORT_PATH ${board_root}/${board}/eiq_examples/mpp/examples/camera_rtsp_mjpeg_view)

mcux_add_source(
    BASE_PATH ${SdkRootDirPath}
    SOURCES examples/eiq_examples/mpp/camera_rtsp_mjpeg_view/camera_rtsp_mjpeg_view.c
            ${board_root}/${board}/eiq_examples/mpp/examples/camera_rtsp_mjpeg_view/mpp_config.h
)

# WiFi sources and headers - all files owned by MPP or mandatory SDK board-HAL files.
# No dependency on any other SDK example (wifi_cli etc.).
mcux_add_source(
    BASE_PATH ${SdkRootDirPath}
    SOURCES components/conn_fwloader/fw_bin/nw61x/nw61x_cpu12_se.c
            examples/_boards/${board}/wifi_bt_config.c
            examples/_boards/${board}/wifi_bt_config.h
            examples/_boards/${board}/sdmmc_config.c
            examples/_boards/${board}/sdmmc_config.h
            ${board_root}/${board}/eiq_examples/mpp/examples/camera_rtsp_mjpeg_view/wifi_config.h
            ${board_root}/${board}/eiq_examples/mpp/examples/camera_rtsp_mjpeg_view/lwipopts.h
            ${board_root}/${board}/eiq_examples/mpp/examples/camera_rtsp_mjpeg_view/lwiphooks.h
)

mcux_add_include(
    BASE_PATH ${SdkRootDirPath}
    INCLUDES ${board_root}/${board}/eiq_examples/mpp/examples/camera_rtsp_mjpeg_view/
             examples/_boards/${board}/
             components/conn_fwloader/fw_bin/nw61x
             components/conn_fwloader/fw_bin/inc/nw61x
)

# board files
include(${SdkRootDirPath}/${board_root}/${board}/eiq_examples/mpp/board.cmake)

# top level
include(${SdkRootDirPath}/CMakeLists.txt)
# board & app specific cmake
include(${SdkRootDirPath}/${board_root}/${board}/eiq_examples/mpp/examples/camera_rtsp_mjpeg_view/reconfig.cmake OPTIONAL)

mcux_add_armgcc_configuration(
    LD "-Xlinker --defsym=__stack_size__=0x1000 -Xlinker --defsym=__heap_size__=0x20000"
)

mcux_convert_binary(BINARY ${APPLICATION_BINARY_DIR}/${MCUX_SDK_PROJECT_NAME}.bin)
