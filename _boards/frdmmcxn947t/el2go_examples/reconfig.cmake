# Fix IAR TrustZone settings
mcux_remove_iar_configuration(
    AS "--cpu=cortex-m33.no_se"
    CC "--cpu=cortex-m33.no_se"
    CX "--cpu=cortex-m33.no_se"
    LD "--cpu=cortex-m33.no_se"
)

mcux_add_iar_configuration(
    AS "--cpu=cortex-m33.no_dsp"
    CC "--cpu=cortex-m33.no_dsp"
    CX "--cpu=cortex-m33.no_dsp"
    LD "--cpu=cortex-m33.no_dsp"
)

# Remove default linker files
mcux_remove_armgcc_linker_script(
    TARGETS debug release
    BASE_PATH ${SdkRootDirPath}
    LINKER ${device_root}/${soc_portfolio}/${soc_series}/${device}/gcc/${CONFIG_MCUX_TOOLCHAIN_LINKER_DEVICE_PREFIX}_flash.ld
)

mcux_remove_iar_linker_script(
    TARGETS debug release
    BASE_PATH ${SdkRootDirPath}
    LINKER ${device_root}/${soc_portfolio}/${soc_series}/${device}/iar/${CONFIG_MCUX_TOOLCHAIN_LINKER_DEVICE_PREFIX}_flash.icf
)

mcux_remove_mdk_linker_script(
    TARGETS debug release
    BASE_PATH ${SdkRootDirPath}
    LINKER ${device_root}/${soc_portfolio}/${soc_series}/${device}/arm/${CONFIG_MCUX_TOOLCHAIN_LINKER_DEVICE_PREFIX}_flash.scf
)

# N10T is supporting ECC+PQC Hybrid ROTKH
mcux_add_macro(
    TOOLCHAINS armgcc iar mdk
    TARGETS debug release
    CC "-DPLATFORM_HYBRID_RKTH_ENABLED"
)