# Copyright 2026 NXP
# SPDX-License-Identifier: BSD-3-Clause

mcux_add_source(
    SOURCES tzm_config.c
            tzm_config.h
)

mcux_add_include(
    INCLUDES .
)

mcux_add_armgcc_linker_script(
    TARGETS xspi_nor_debug xspi_nor_release
    BASE_PATH ${SdkRootDirPath}
    LINKER ${device_root}/${soc_portfolio}/${soc_series}/${device}/gcc/${CONFIG_MCUX_TOOLCHAIN_LINKER_DEVICE_PREFIX}_xspi_nor_s.ld
)

mcux_add_iar_linker_script(
    TARGETS xspi_nor_debug xspi_nor_release
    BASE_PATH ${SdkRootDirPath}
    LINKER ${device_root}/${soc_portfolio}/${soc_series}/${device}/iar/${CONFIG_MCUX_TOOLCHAIN_LINKER_DEVICE_PREFIX}_xspi_nor_s.icf
)


# Start of the normal world vector table: NS flash half (0x60400000) + m_app_image_offset (0xC000).
mcux_add_macro(
    TOOLCHAINS armgcc iar
    TARGETS xspi_nor_debug xspi_nor_release
    CC "-DDEMO_CODE_START_NS=0x6040C000U"
)
