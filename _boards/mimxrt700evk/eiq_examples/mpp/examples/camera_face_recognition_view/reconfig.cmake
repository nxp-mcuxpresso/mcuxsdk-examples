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
    -DSDK_DEBUGCONSOLE=1"
    CX "DconfigGENERATE_RUN_TIME_STATS=1 \
    -DHAL_TIMER_PRECISION_1_US \
    -DUSE_PSRAM_JPG_BUFFERS \
    -DPRINTF_FLOAT_ENABLE=1 \
    -DDEBUG_CONSOLE_RX_ENABLE=0 \
    -DDEBUG_CONSOLE_TRANSFER_NON_BLOCKING \
    -DSDK_DEBUGCONSOLE=1"
)

# =============================================================================
# Camera profile selection
# -----------------------------------------------------------------------------
# To switch between camera sources, change the single line below to one of:
#   OV  : OV (on-board) camera
#   USB : USB camera or static image
# No other edits are required: the settings are selected automatically through
# the per-profile variables defined underneath.
# =============================================================================
set(CAMERA_PROFILE "OV")

# Per-profile settings. Add/modify values here, keep the <PROFILE>_ prefix.
# OV (on-board) camera profile
set(OV_RTOS_HEAP_SIZE  "1200")
set(OV_NCACHE_SIZE     "0x00390000")

# USB camera / static image profile
set(USB_RTOS_HEAP_SIZE "2000")
set(USB_NCACHE_SIZE    "0x00280000")

# Resolve the active profile via variable-name indirection (no if required).
set(RTOS_HEAP_SIZE "${${CAMERA_PROFILE}_RTOS_HEAP_SIZE}")
set(NCACHE_SIZE    "${${CAMERA_PROFILE}_NCACHE_SIZE}")

message(STATUS "camera_face_recognition_view: using '${CAMERA_PROFILE}' camera "
               "profile (RTOS_HEAP_SIZE=${RTOS_HEAP_SIZE}, "
               "__ncache_size__=${NCACHE_SIZE})")

mcux_add_macro(
    CC "-DRTOS_HEAP_SIZE=${RTOS_HEAP_SIZE}"
)

# increase __ncache_size__ also increases the size of npu_ncache section
# accessible to NPU
mcux_add_armgcc_configuration(
    LD "-Xlinker --defsym=__ncache_size__=${NCACHE_SIZE}"
)
# =============================================================================

mcux_add_linker_symbol(
    SYMBOLS "__stack_size__=0x4000 \
             __heap_size__=0x2000 \
            "
)
