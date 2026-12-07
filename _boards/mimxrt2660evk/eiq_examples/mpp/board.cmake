# lists board specific files for SDK

mcux_add_include(
    BASE_PATH ${SdkRootDirPath}/${board_root}/${board}/eiq_examples/mpp
    INCLUDES drivers
             inc
)

mcux_add_source(
    BASE_PATH ${SdkRootDirPath}
    SOURCES ${board_root}/${board}/eiq_examples/mpp/inc/FreeRTOSConfig.h
            ${board_root}/${board}/eiq_examples/mpp/inc/fsl_debug_console_conf.h
            ${board_root}/${board}/eiq_examples/mpp/inc/stm_config.h
            ${board_root}/${board}/eiq_examples/mpp/drivers/camera_config.h
            middleware/eiq/mpp/hal/hal_${board}.c
)

# GCID_REV_CID is not used: the GPU is the FlexGPU (middleware.flexgpu), not a GC555.
# DEMO_PANEL and DEMO_FRAME_RATE come from the display_support project segment (Kconfig).
mcux_add_macro(
    CC "-DCUSTOM_VGLITE_MEMORY_CONFIG=1 \
        -DFSL_SDK_DRIVER_QUICK_ACCESS_ENABLE=1 \
        -DBOARD_USE_PCAL6524=1"
)

# Keep newlib-nano float support for printf/snprintf ("%f") in all examples
# and tests. The SDK debug console PRINTF float support (PRINTF_FLOAT_ENABLE)
# stays configured per example/test.
mcux_add_configuration(
    LD "-u _printf_float"
)

# core specific cmake
include(${SdkRootDirPath}/${board_root}/${board}/eiq_examples/mpp/src/reconfig.cmake)
