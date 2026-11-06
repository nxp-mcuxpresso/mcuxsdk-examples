# Copyright 2026 NXP
# SPDX-License-Identifier: BSD-3-Clause

# Remove the default linker scripts; they are replaced by the secure/non-secure ones in the nested cmake files.
mcux_remove_armgcc_linker_script(
    TARGETS xspi_nor_debug xspi_nor_release
    BASE_PATH ${SdkRootDirPath}
    LINKER ${device_root}/${soc_portfolio}/${soc_series}/${device}/gcc/${CONFIG_MCUX_TOOLCHAIN_LINKER_DEVICE_PREFIX}_xspi_nor.ld
)

mcux_remove_iar_linker_script(
    TARGETS xspi_nor_debug xspi_nor_release
    BASE_PATH ${SdkRootDirPath}
    LINKER ${device_root}/${soc_portfolio}/${soc_series}/${device}/iar/${CONFIG_MCUX_TOOLCHAIN_LINKER_DEVICE_PREFIX}_xspi_nor.icf
)
