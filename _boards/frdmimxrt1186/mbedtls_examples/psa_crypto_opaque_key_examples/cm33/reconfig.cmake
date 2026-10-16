
mcux_add_source(
    BASE_PATH ${SdkRootDirPath}
    SOURCES ${board_root}/${board}/mbedtls_examples/psa_crypto_opaque_key_examples/psa_crypto_user_config.h
)

mcux_add_include(
    BASE_PATH ${SdkRootDirPath}
    INCLUDES ${board_root}/${board}/mbedtls_examples/psa_crypto_opaque_key_examples
)

mcux_add_macro(
    "TF_PSA_CRYPTO_USER_CONFIG_FILE=\\\"psa_crypto_user_config.h\\\""
)

mcux_add_macro(
    CC "-DLFS_NO_INTRINSICS=1"
)

# mflash_drv and fsl_flexspi must run from RAM when executing in place from the same FlexSPI flash
mcux_remove_iar_linker_script(
    BASE_PATH ${SdkRootDirPath}
    TARGETS flexspi_nor_debug flexspi_nor_release
    LINKER ${device_root}/RT/RT1180/MIMXRT1186/iar/MIMXRT1186xxxxx_cm33_flexspi_nor.icf
)

mcux_remove_armgcc_linker_script(
    BASE_PATH ${SdkRootDirPath}
    TARGETS flexspi_nor_debug flexspi_nor_release
    LINKER ${device_root}/RT/RT1180/MIMXRT1186/gcc/MIMXRT1186xxxxx_cm33_flexspi_nor.ld
)

mcux_add_iar_linker_script(
    BASE_PATH ${SdkRootDirPath}
    TARGETS flexspi_nor_debug flexspi_nor_release
    LINKER ${board_root}/${board}/mbedtls_examples/linker/MIMXRT1186xxxxx_cm33_flexspi_nor.icf
)

mcux_add_armgcc_linker_script(
    BASE_PATH ${SdkRootDirPath}
    TARGETS flexspi_nor_debug flexspi_nor_release
    LINKER ${board_root}/${board}/mbedtls_examples/linker/MIMXRT1186xxxxx_cm33_flexspi_nor.ld
)

mcux_remove_mdk_linker_script(
    BASE_PATH ${SdkRootDirPath}
    TARGETS flexspi_nor_debug flexspi_nor_release
    LINKER ${device_root}/RT/RT1180/MIMXRT1186/arm/MIMXRT1186xxxxx_cm33_flexspi_nor.scf
)

mcux_add_mdk_linker_script(
    BASE_PATH ${SdkRootDirPath}
    TARGETS flexspi_nor_debug flexspi_nor_release
    LINKER ${board_root}/${board}/mbedtls_examples/linker/MIMXRT1186xxxxx_cm33_flexspi_nor.scf
)
