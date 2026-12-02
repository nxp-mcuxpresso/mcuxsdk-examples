# Copyright 2025-2026 NXP
# SPDX-License-Identifier: BSD-3-Clause

mcux_add_source(
    BASE_PATH ${SdkRootDirPath}/middleware/wireless/ble_controller/boards/mcxw72evk_nbu/nbu_ble/
    SOURCES app_preinclude.h
	PREINCLUDE TRUE
)

# Linker symbols
mcux_add_linker_symbol(
    SYMBOLS "gHadmAttackDetectionEnable_d=1"
)

# Enable HADM Attack detection (compile definition, all toolchains incl. IAR)
mcux_add_macro(gHadmAttackDetectionEnable_d=1)

# Enable assert on release build.
include(${SdkRootDirPath}/examples/_common/project_segments/wireless/wireless_nbu/enable_assert_release.cmake)

mcux_add_source(
    SOURCES ../readme.txt
)
