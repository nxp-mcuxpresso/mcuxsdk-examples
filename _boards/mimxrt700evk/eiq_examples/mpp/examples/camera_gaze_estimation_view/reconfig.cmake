# board+application specific cmake

mcux_add_source(
        BASE_PATH ${SdkRootDirPath}
        SOURCES middleware/eiq/mpp/hal/camera_usb/host_video.c
                middleware/eiq/mpp/hal/camera_usb/host_video.h
)

mcux_add_include(
    BASE_PATH ${SdkRootDirPath}
    INCLUDES middleware/eiq/mpp/hal/camera_usb
)

mcux_add_macro(
    CC "-DRTOS_HEAP_SIZE=2500 \
    -DHAL_TIMER_PRECISION_1_US \
    -DconfigGENERATE_RUN_TIME_STATS=1 \
    -DUSE_PSRAM_JPG_BUFFERS \
    -DPRINTF_FLOAT_ENABLE=1"
    CX "DconfigGENERATE_RUN_TIME_STATS=1 \
    -DHAL_TIMER_PRECISION_1_US \
    -DUSE_PSRAM_JPG_BUFFERS \
    -DPRINTF_FLOAT_ENABLE=1"
)

# USE_STATIC_VIDEO
mcux_add_macro(
    CC "-DSD_CARD_ENABLED"
)

#increase __ncache_size__ also increases the size of npu_ncache section accessible to NPU
mcux_add_armgcc_configuration(
  LD "-Xlinker --defsym=__ncache_size__=0x00300000"
)


