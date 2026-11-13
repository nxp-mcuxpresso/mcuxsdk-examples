# list core specific files for SDK (RT2660 is single-core Cortex-M85)

mcux_add_source(
    BASE_PATH ${SdkRootDirPath}
    SOURCES ${board_root}/${board}/eiq_examples/mpp/src/hardware_init.c
            ${board_root}/${board}/eiq_examples/mpp/src/stm_config.c
            ${board_root}/${board}/eiq_examples/mpp/inc/app.h
)

# flexgpu middleware: tn_color.c has an unused function (GCC13 -Werror), as in the SDK card example
mcux_add_armgcc_configuration(
    CC "-Wno-unused-function -fno-if-conversion -fno-if-conversion2 -Wno-error=array-bounds"
)


# Use the MPP PSRAM linker script (defines __NCACHE_REGION_START, __HeapLimit, ... for BOARD_ConfigMPU())
mcux_remove_armgcc_linker_script(
    TARGETS flexspi_nor_psram_debug flexspi_nor_psram_release xspi_nor_psram_debug xspi_nor_psram_release
    BASE_PATH ${SdkRootDirPath}
    LINKER ${device_root}/${soc_portfolio}/${soc_series}/${device}/gcc/${CONFIG_MCUX_TOOLCHAIN_LINKER_DEVICE_PREFIX}_xspi_nor_psram.ld
)

mcux_remove_armgcc_linker_script(
    TARGETS flexspi_nor_debug flexspi_nor_release flexspi_nor_sdram_debug flexspi_nor_sdram_release
    BASE_PATH ${SdkRootDirPath}
    LINKER ${device_root}/${soc_portfolio}/${soc_series}/${device}/gcc/${CONFIG_MCUX_TOOLCHAIN_LINKER_DEVICE_PREFIX}_xspi_nor.ld
)

mcux_add_armgcc_linker_script(
    TARGETS flexspi_nor_psram_debug flexspi_nor_psram_release xspi_nor_psram_debug xspi_nor_psram_release flexspi_nor_debug flexspi_nor_release flexspi_nor_sdram_debug flexspi_nor_sdram_release
    BASE_PATH ${SdkRootDirPath}/${board_root}/${board}/eiq_examples/mpp/linker_files
    LINKER MIMXRT2663xxxxx_xspi_nor_psram.ld
)

# PSRAM boot header and cold-boot settings, as in the SDK card_freertos example:
# SKIP_SYSCLK_INIT (ROM/XMCD already set up the clock), and zero-init of .ncache and .qadata.
mcux_add_macro(
    TARGETS xspi_nor_psram_debug xspi_nor_psram_release flexspi_nor_psram_debug flexspi_nor_psram_release flexspi_nor_debug flexspi_nor_release flexspi_nor_sdram_debug flexspi_nor_sdram_release
    CC "-DUSE_PSRAM=1 -DXIP_BOOT_HEADER_ENABLE=1 -DXIP_EXTERNAL_FLASH=1 \
        -DSKIP_SYSCLK_INIT=1 \
        -D__STARTUP_INITIALIZE_NONCACHEDATA \
        -D__STARTUP_INITIALIZE_QADATA"
    CX "-DUSE_PSRAM=1 -DXIP_BOOT_HEADER_ENABLE=1 -DXIP_EXTERNAL_FLASH=1 \
        -DSKIP_SYSCLK_INIT=1 \
        -D__STARTUP_INITIALIZE_NONCACHEDATA \
        -D__STARTUP_INITIALIZE_QADATA"
)

# Heap/stack sizes, as in the SDK card_freertos example
mcux_add_armgcc_configuration(
    TARGETS xspi_nor_psram_debug xspi_nor_psram_release flexspi_nor_psram_debug flexspi_nor_psram_release flexspi_nor_debug flexspi_nor_release flexspi_nor_sdram_debug flexspi_nor_sdram_release
    LD "-Xlinker --defsym=__heap_size__=0x2000 \
        -Xlinker --defsym=__stack_size__=0x2000"
)
