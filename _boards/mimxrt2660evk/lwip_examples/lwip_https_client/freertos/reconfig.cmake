# Copyright 2026 NXP
#
# SPDX-License-Identifier: BSD-3-Clause

include(${CMAKE_CURRENT_LIST_DIR}/../../common/enet/reconfig.cmake)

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

# psa_crypto_init() runs in init_task (sys_thread_new, size in bytes); the
# software CTR_DRBG seed overflows the default 1024 B, as on the bm main stack.
mcux_add_macro(CC "-DINIT_THREAD_STACKSIZE=6000")

# Software-only TLS needs more heap than the default 0x18000 B (same
# PSA_ERROR_INSUFFICIENT_MEMORY as the httpssrv examples). 0x20000 is the
# maximum that fits in SRAM2 below the non-cacheable region.
mcux_remove_linker_symbol(
    SYMBOLS "__heap_size__=0x18000"
)
mcux_add_linker_symbol(
    SYMBOLS "__heap_size__=0x20000"
)

mcux_add_armgcc_configuration(TARGETS debug CC "-Os")
mcux_remove_armgcc_configuration(TARGETS debug CC "-O0")
mcux_add_iar_configuration(TARGETS debug CC "-Ohz")
mcux_remove_iar_configuration(TARGETS debug CC "-On")
