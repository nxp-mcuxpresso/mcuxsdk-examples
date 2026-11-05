# Copyright 2026 NXP
#
# SPDX-License-Identifier: BSD-3-Clause

# The TrustZone examples run from the TCMs: replace the board's default RAM
# linker script by the device's _ram_s.ld / _ram_ns.ld (added by the secure and
# the non-secure application).
mcux_remove_armgcc_linker_script(
    TARGETS debug release
    BASE_PATH ${SdkRootDirPath}
    LINKER ${device_root}/${soc_portfolio}/${soc_series}/${device}/gcc/${CONFIG_MCUX_TOOLCHAIN_LINKER_DEVICE_PREFIX}_ram.ld
)
