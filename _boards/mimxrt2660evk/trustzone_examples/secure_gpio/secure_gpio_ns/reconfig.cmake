# Copyright 2026 NXP
# SPDX-License-Identifier: BSD-3-Clause

mcux_add_armgcc_linker_script(
    TARGETS xspi_nor_debug xspi_nor_release
    BASE_PATH ${SdkRootDirPath}
    LINKER ${device_root}/${soc_portfolio}/${soc_series}/${device}/gcc/${CONFIG_MCUX_TOOLCHAIN_LINKER_DEVICE_PREFIX}_xspi_nor_ns.ld
)

mcux_add_iar_linker_script(
    TARGETS xspi_nor_debug xspi_nor_release
    BASE_PATH ${SdkRootDirPath}
    LINKER ${device_root}/${soc_portfolio}/${soc_series}/${device}/iar/${CONFIG_MCUX_TOOLCHAIN_LINKER_DEVICE_PREFIX}_xspi_nor_ns.icf
)

mcux_add_iar_configuration(
    TARGETS xspi_nor_debug xspi_nor_release
    LD "--config_def=__stack_size__=0x1000"
)

mcux_add_armgcc_configuration(
    TARGETS xspi_nor_debug xspi_nor_release
    LD "-Xlinker --defsym=__stack_size__=0x1000"
)
