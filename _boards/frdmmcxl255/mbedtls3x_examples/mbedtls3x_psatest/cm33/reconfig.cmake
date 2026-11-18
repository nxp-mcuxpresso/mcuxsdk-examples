# MCXL255 flash is too small for the full PSA feature set of the example, trim
# the PSA mechanisms which are not exercised by psa-arch-tests on this target.
mcux_add_source(
    BASE_PATH ${SdkRootDirPath}
    SOURCES ${board_root}/${board}/mbedtls3x_examples/mbedtls3x_psatest/cm33/psatest_psa_crypto_user_config.h
)

mcux_add_include(
    BASE_PATH ${SdkRootDirPath}
    INCLUDES ${board_root}/${board}/mbedtls3x_examples/mbedtls3x_psatest/cm33
)

mcux_add_macro(
    "-DMBEDTLS_PSA_CRYPTO_USER_CONFIG_FILE=\\\"psatest_psa_crypto_user_config.h\\\""
)

# ARMGCC debug, IAR debug and release target does not fit; slightly increase optimization as workaround
mcux_remove_armgcc_configuration(
    TARGETS debug
    CC "-O0"
    CX "-O0"
)

mcux_add_armgcc_configuration(
    TARGETS debug
    CC "-Os"
    CX "-Os"
)

mcux_remove_iar_configuration(
    TARGETS debug
    CC "-On"
    CX "-On"
)

mcux_remove_iar_configuration(
    TARGETS release
    CC "-Oh"
    CX "-Oh"
)

mcux_add_iar_configuration(
    TARGETS debug release
    CC "-Ohz"
    CX "-Ohz"
)

# The device default IAR linker reserves 32 KB of flash (0x5E000-0x65FFF) for a
# secondary (core1) image. mbedtls3x_psatest is a single-core CM33 application
# and ships no core1 image, so reclaim that flash for .text.
mcux_remove_iar_linker_script(
    BASE_PATH ${SdkRootDirPath}
    TARGETS debug release
    LINKER ${device_root}/MCX/MCXL/MCXL255/iar/MCXL255_cm33_flash.icf
)

mcux_add_iar_linker_script(
    BASE_PATH ${SdkRootDirPath}
    TARGETS debug release
    LINKER ${board_root}/${board}/mbedtls3x_examples/mbedtls3x_psatest/cm33/linkers/MCXL255_cm33_flash.icf
)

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

# Same as IAR above: the device default MDK scatter file reserves 32 KB of flash
# (0x5E000-0x65FFF) for a secondary (core1) image. Reclaim it for ER_m_text,
# otherwise the MDK debug image overflows flash.
mcux_remove_mdk_linker_script(
    BASE_PATH ${SdkRootDirPath}
    TARGETS debug release
    LINKER ${device_root}/MCX/MCXL/MCXL255/arm/MCXL255_cm33_flash.scf
)

mcux_add_mdk_linker_script(
    BASE_PATH ${SdkRootDirPath}
    TARGETS debug release
    LINKER ${board_root}/${board}/mbedtls3x_examples/mbedtls3x_psatest/cm33/linkers/MCXL255_cm33_flash.scf
)
