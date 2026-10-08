#
# Copyright 2025-2026 NXP
#
# SPDX-License-Identifier: BSD-3-Clause

# Remove no_se and/or m33 from IAR FLags
mcux_remove_iar_configuration(
        AS "--cpu=cortex-m33.no_se"
        CC "--cpu=cortex-m33.no_se"
        CX "--cpu=cortex-m33.no_se"
        LD "--cpu=cortex-m33.no_se"
)
#
## And then this will add Trust Zone Enable clicky button checked in IAR GUI Project
mcux_add_iar_configuration(
    AS "--cpu=cortex-m33"
    CC "--cpu=cortex-m33"
    CX "--cpu=cortex-m33"
    LD "--cpu=cortex-m33"
)

# TFM_CRYPTO_TEST_SINGLE_PART_FUNCS is removed only to reduce the tfm_regression
# image size so that it fits in the available memory. This single crypto test
# is still covered by tfm_psatest (PSA Arch Tests), and upstream TF-M runs it
# as part of tfm_regression for this board.
mcux_remove_macro(
    TOOLCHAINS armgcc iar
    TARGETS debug release
    CC "-DCRYPTO_HW_ACCELERATOR\
        -DTFM_CRYPTO_TEST_SINGLE_PART_FUNCS"
)
