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

# Software-only TLS needs more heap than the default 110000 B: record encryption
# fails with PSA_ERROR_INSUFFICIENT_MEMORY. 0x20000 is the maximum that fits in
# SRAM2 below the non-cacheable region (MIMXRT2663xxxxx_xspi_nor.ld).
mcux_remove_linker_symbol(
    SYMBOLS "__heap_size__=110000"
)
mcux_add_linker_symbol(
    SYMBOLS "__heap_size__=0x20000"
)

# The httpssrv component defines MBEDTLS_THREADING_ALT, so threading.h needs
# threading_alt.h. Add the PSA crypto OSAL only; no HW crypto driver is pulled in.
mcux_add_source(
  BASE_PATH ${SdkRootDirPath} SOURCES
  components/psa_crypto_driver/osal/threading_alt.h
  components/psa_crypto_driver/osal/osal_mutex.h
  components/psa_crypto_driver/osal/frtos/threading_alt.c
  components/psa_crypto_driver/osal/frtos/osal_mutex.c)

mcux_add_include(
  BASE_PATH ${SdkRootDirPath} INCLUDES
  components/psa_crypto_driver/osal
  components/psa_crypto_driver/osal/frtos)

mcux_add_armgcc_configuration(TARGETS debug CC "-Os")
mcux_remove_armgcc_configuration(TARGETS debug CC "-O0")
mcux_add_iar_configuration(TARGETS debug CC "-Ohz")
mcux_remove_iar_configuration(TARGETS debug CC "-On")
