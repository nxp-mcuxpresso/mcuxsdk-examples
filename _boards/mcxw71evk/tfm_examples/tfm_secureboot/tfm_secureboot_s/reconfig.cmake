#
# Copyright 2025-2026 NXP
#
# SPDX-License-Identifier: BSD-3-Clause

include(${SdkRootDirPath}/${board_root}/${board}/tfm_examples/reconfig.cmake OPTIONAL)

mcux_add_source(
    BASE_PATH ${SdkRootDirPath}/${board_root}/${board}/tfm_examples/tfm_secureboot
    SOURCES 
            README.txt
            scripts/*.*
            scripts/spt_workspace/bootable_images/*.*
            scripts/spt_workspace/configs/*.*
            scripts/spt_workspace/debug_auth/*.*
            scripts/spt_workspace/input/*.*
            scripts/spt_workspace/keys/*.*
            scripts/steps/*.*
)

#add cc-defines
mcux_add_macro(
     CC "-DPRINTF_ADVANCED_ENABLE=1\
       -DOCOTP_NV_COUNTERS_RAM_EMULATION=1\
       -DOTP_NV_COUNTERS_RAM_EMULATION\
       "
)
#mdk configurations:
mcux_remove_mdk_configuration(
    TARGETS debug
    CC "-O1"
    CX "-O1"
)
mcux_add_mdk_configuration(
    TARGETS debug
    CC "-Oz"
    CX "-Oz"
)

#armgcc configurations
mcux_remove_macro(
    TOOLCHAINS armgcc
    TARGETS debug
    CC "-DDEBUG"
)
mcux_add_macro(
    TOOLCHAINS armgcc
    TARGETS debug
    CC "-DNDEBUG"
)
mcux_remove_armgcc_configuration(
    TARGETS debug
    CC "-O0"
    CX "-O0"
)
mcux_add_armgcc_configuration(
    TARGETS debug
    CC "-O1"
    CX "-O1"
)
mcux_add_armgcc_configuration(
    CC "-Wno-format"
)

#iar configurations
mcux_remove_iar_configuration(
    TARGETS debug
    CX "--diag_suppress=Pa082,Pa050"
    CC "--diag_suppress=Pa082,Pa050 -On"
)

mcux_add_iar_configuration(
    TARGETS debug
    CC "-Oh"
)

# Disable IAR function inlining for the TF-M secure image, matching the
# debug configuration, which already builds with --no_inline. With inlining
# enabled the secure image fails to run, faulting during early platform
# initialization. The suspected area is the clock and LPUART driver code,
# but those drivers are shared by many devices, so the option is applied
# here per board instead of globally.
mcux_add_iar_configuration(
    TARGETS debug release
    CC "--no_inline"
)
