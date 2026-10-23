# Copyright 2026 NXP
#
# SPDX-License-Identifier: BSD-3-Clause

include(${CMAKE_CURRENT_LIST_DIR}/../../common/enet_qos/reconfig.cmake)

# mbedTLS is built fully in software on RT2660: the ELE S100 PSA driver is
# disabled in prj.conf (it does not yet cover every operation TLS needs, e.g.
# ELE_GenericRsa is a stub on S100) and HW acceleration is turned off here.
mcux_add_macro(CC "-DMBEDCRYPTO_MCUX_CRYPTO_HW_ACCELERATOR=0")

# HW_ACCELERATOR=0 also drops MBEDTLS_ENTROPY_HARDWARE_ALT, which leaves the
# entropy context without sources (psa_crypto_init() returns -148). Re-enable it
# and provide mbedtls_hardware_poll() from a deterministic software stub.
# The stub is NOT random: demonstration only, not a secure TLS configuration.
mcux_add_macro(CC "-DMBEDTLS_ENTROPY_HARDWARE_ALT")
mcux_add_source(
  BASE_PATH ${SdkRootDirPath} SOURCES
  ${board_root}/${board}/lwip_examples/common/hardware_poll.c)

# psa_crypto_init() runs on the main stack in the bm variant; the CTR_DRBG seed
# (aes_gen_tables) overflows the default 1000 B stack and trips MSPLIM (STKOF).
mcux_remove_linker_symbol(
    SYMBOLS "__stack_size__=1000"
)
mcux_add_linker_symbol(
    SYMBOLS "__stack_size__=6000"
)

mcux_add_armgcc_configuration(TARGETS debug psram_debug CC "-Os")
mcux_remove_armgcc_configuration(TARGETS debug psram_debug CC "-O0")
mcux_add_iar_configuration(TARGETS debug psram_debug CC "-Ohz")
mcux_remove_iar_configuration(TARGETS debug psram_debug CC "-On")
