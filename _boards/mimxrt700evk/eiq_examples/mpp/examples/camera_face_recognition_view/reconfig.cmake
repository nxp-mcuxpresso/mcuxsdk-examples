# board+application specific cmake

mcux_add_source(
        BASE_PATH ${SdkRootDirPath}
        SOURCES ${board_root}/${board}/eiq_examples/mpp/drivers/dsp_config.h
                middleware/eiq/mpp/hal/camera_usb/host_video.c
                middleware/eiq/mpp/hal/camera_usb/host_video.h
    )

mcux_add_include(
    BASE_PATH ${SdkRootDirPath}
    INCLUDES middleware/eiq/mpp/hal/camera_usb
)

mcux_add_macro(
    CC "-DHAL_TIMER_PRECISION_1_US \
    -DconfigGENERATE_RUN_TIME_STATS=1 \
    -DUSE_PSRAM_JPG_BUFFERS \
    -DPRINTF_FLOAT_ENABLE=1 \
    -DDEBUG_CONSOLE_RX_ENABLE=0 \
    -DDEBUG_CONSOLE_TRANSFER_NON_BLOCKING \
    -DDEBUG_CONSOLE_TRANSMIT_BUFFER_LEN=4096U \
    -DSDK_DEBUGCONSOLE=1"
    CX "-DconfigGENERATE_RUN_TIME_STATS=1 \
    -DHAL_TIMER_PRECISION_1_US \
    -DUSE_PSRAM_JPG_BUFFERS \
    -DPRINTF_FLOAT_ENABLE=1 \
    -DDEBUG_CONSOLE_RX_ENABLE=0 \
    -DDEBUG_CONSOLE_TRANSFER_NON_BLOCKING \
    -DDEBUG_CONSOLE_TRANSMIT_BUFFER_LEN=4096U \
    -DSDK_DEBUGCONSOLE=1"
)

# =============================================================================
# Camera profile selection
# -----------------------------------------------------------------------------
# CAMERA_PROFILE is the ONLY supported way to select the camera source. Values:
#   OV           : OV (on-board) camera
#   USB          : USB UVC camera (injects -DUSE_USB_CAMERA)
#   STATIC_IMAGE : static image instead of a live camera (injects -DUSE_STATIC_IMAGE)
# It can be given on the command line without editing this file, e.g.
#   python3 build_mpp.py ... -M CAMERA_PROFILE=USB
#   west build ... -DCAMERA_PROFILE=USB
# When it is not given (e.g. building from VS Code), the profile set in the
# "Profile used when CAMERA_PROFILE is not given" line below is used: edit that
# line to select the camera, then do a pristine (clean) build.
# No other edits are required: the camera-source define and the memory settings
# are selected automatically through the per-profile variables defined below.
# Do not define USE_USB_CAMERA / USE_STATIC_IMAGE anywhere else (sources,
# mpp_config.h, IDE or -f build flags), otherwise the build may not work.
# =============================================================================
# Per-profile settings. Add/modify values in the matching branch below.
# NOTE: keep the mcux_add_* calls inside the branches with literal values.
# The SDK generator parser (ecosystem cmake_parser.rb) does not expand plain
# set() variables, does not support DEFINED, elseif or else, and skips these
# branches, so no unexpanded ${...} reaches the generated project data.
# Profile used when CAMERA_PROFILE is not given (e.g. VS Code builds).
# Change "OV" to "USB" or "STATIC_IMAGE" here to select another camera source.
if ("${CAMERA_PROFILE}" STREQUAL "")
    set(CAMERA_PROFILE "OV")
endif ()

if ("${CAMERA_PROFILE}" STREQUAL "OV")
    # OV (on-board) camera profile
    set(CAMERA_DEFINE  "")
    set(RTOS_HEAP_SIZE "1200")
    set(NCACHE_SIZE    "0x00390000")
    mcux_add_macro(
        CC "-DRTOS_HEAP_SIZE=1200"
    )
    # increase __ncache_size__ also increases the size of npu_ncache section accessible to NPU
    mcux_add_armgcc_configuration(
        LD "-Xlinker --defsym=__ncache_size__=0x00390000"
    )
elseif ("${CAMERA_PROFILE}" STREQUAL "USB")
    # USB camera profile
    set(CAMERA_DEFINE  "-DUSE_USB_CAMERA")
    set(RTOS_HEAP_SIZE "2000")
    set(NCACHE_SIZE    "0x00280000")
    mcux_add_macro(
        CC "-DRTOS_HEAP_SIZE=2000 -DUSE_USB_CAMERA"
        CX "-DUSE_USB_CAMERA"
    )
    # increase __ncache_size__ also increases the size of npu_ncache section accessible to NPU
    mcux_add_armgcc_configuration(
        LD "-Xlinker --defsym=__ncache_size__=0x00280000"
    )
elseif ("${CAMERA_PROFILE}" STREQUAL "STATIC_IMAGE")
    # Static image profile
    set(CAMERA_DEFINE  "-DUSE_STATIC_IMAGE")
    set(RTOS_HEAP_SIZE "2000")
    set(NCACHE_SIZE    "0x00280000")
    mcux_add_macro(
        CC "-DRTOS_HEAP_SIZE=2000 -DUSE_STATIC_IMAGE"
        CX "-DUSE_STATIC_IMAGE"
    )
    # increase __ncache_size__ also increases the size of npu_ncache section accessible to NPU
    mcux_add_armgcc_configuration(
        LD "-Xlinker --defsym=__ncache_size__=0x00280000"
    )
else ()
    message(FATAL_ERROR "camera_face_recognition_view: unknown CAMERA_PROFILE '${CAMERA_PROFILE}' "
                        "(expected OV, USB or STATIC_IMAGE)")
endif ()

message(STATUS "camera_face_recognition_view: using '${CAMERA_PROFILE}' camera "
               "profile (define='${CAMERA_DEFINE}', "
               "RTOS_HEAP_SIZE=${RTOS_HEAP_SIZE}, "
               "__ncache_size__=${NCACHE_SIZE})")

# =============================================================================

mcux_add_linker_symbol(
    SYMBOLS "__stack_size__=0x4000 \
             __heap_size__=0x2000 \
            "
)
