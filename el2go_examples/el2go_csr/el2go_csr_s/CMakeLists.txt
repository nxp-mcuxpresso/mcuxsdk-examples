# Copyright 2026 NXP
#
# SPDX-License-Identifier: BSD-3-Clause
cmake_minimum_required(VERSION 3.30.0)

include(${SdkRootDirPath}/cmake/extension/mcux.cmake)

project(el2go_csr_s LANGUAGES C CXX ASM PROJECT_BOARD_PORT_PATH ${board_root}/${board}/el2go_examples/el2go_csr/el2go_csr_s)

include(${SdkRootDirPath}/CMakeLists.txt)
include(${SdkRootDirPath}/${board_root}/${board}/el2go_examples/el2go_csr/el2go_csr_s/reconfig.cmake)

mcux_add_macro(
    CC "-DTFM_SPM_LOG_LEVEL=TFM_SPM_LOG_LEVEL_INFO\
        -DTFM_PARTITION_LOG_LEVEL=TFM_PARTITION_LOG_LEVEL_INFO\
        -DTFM_SP_LOG_RAW_ENABLED\
        -DDAUTH_CHIP_DEFAULT\
        -D__SEMIHOST_HARDFAULT_DISABLE\
        -DENABLE_HEAP\
        -DNS_HEAP_SIZE=0x00004000\
        -DNS_STACK_SIZE=0x00004000"
)

mcux_add_source(
    BASE_PATH ${SdkRootDirPath}
    SOURCES middleware/nxp_iot_agent/port/tf_psa_crypto_config/crypto_config_user_x509_common.h
            middleware/nxp_iot_agent/port/tf_psa_crypto_config/el2go_csr_crypto_config_user_bare_metal.h
)

mcux_add_include(
    BASE_PATH ${SdkRootDirPath}
    INCLUDES middleware/nxp_iot_agent/port/tf_psa_crypto_config
)

mcux_add_macro(
    CC "TF_PSA_CRYPTO_USER_CONFIG_FILE=\\\"el2go_csr_crypto_config_user_bare_metal.h\\\"\
        "
)

# Create directory for CMSE import library to stay compatible with IDE builds
file(MAKE_DIRECTORY ${APPLICATION_BINARY_DIR}/${CONFIG_TOOLCHAIN})

# CMSE config
mcux_add_armgcc_configuration(
    CC "-mcmse\
        -Wno-unused-variable -Wno-unused-value -Wno-unused-function -Wno-unused-but-set-variable -Wno-return-type -Wno-bool-operation -Wno-maybe-uninitialized -Wno-format"
    LD "-Wl,--cmse-implib\
        -Wl,--out-implib=${APPLICATION_BINARY_DIR}/${CONFIG_TOOLCHAIN}/el2go_csr_s${core_id_suffix_name}_CMSE_lib.o"
)

mcux_add_iar_configuration(
    CC "--cmse\
        --diag_suppress=Pa039,Pe068,Pa084,Pe111,Pe174,Pa181,Pe188,Pe223,Pe546,Pe550,Pe940,Pe177,Pa082"
    LD "--import_cmse_lib_out=${APPLICATION_BINARY_DIR}/${CONFIG_TOOLCHAIN}/el2go_csr_s${core_id_suffix_name}_CMSE_lib.o"
)

mcux_add_mdk_configuration(
    CC "-mcmse"
    LD "--import-cmse-lib-out=${APPLICATION_BINARY_DIR}/${CONFIG_TOOLCHAIN}/el2go_csr_s${core_id_suffix_name}_CMSE_lib.o\
        --diag_suppress=6329"
)

mcux_add_custom_command(
    TOOLCHAINS armgcc
    BUILD_EVENT PRE_BUILD
    BUILD_COMMAND ${TOOLCHAIN_DIR}/bin/arm-none-eabi-gcc -D${device}${core_id_suffix_name}_SERIES ${TFM_LINKER_DEFINES_IMPORT} -E -P -xc 
    -I ${SdkRootDirPath}/middleware/tfm/tf-m/platform/ext/target/nxp/${board}/partition
    -I ${SdkRootDirPath}/middleware/tfm/tf-m/platform/ext/common
    ${SdkRootDirPath}/middleware/tfm/tf-m/platform/ext/target/nxp/common/armgcc/tfm_common_s.ld
    -o ${SdkRootDirPath}/middleware/tfm/tf-m/platform/ext/target/nxp/common/armgcc/tfm_common_s_pre.ld
)

mcux_add_custom_command(
    TOOLCHAINS iar
    BUILD_EVENT PRE_BUILD
    BUILD_COMMAND ${CC} -D${device}${core_id_suffix_name}_SERIES ${TFM_LINKER_DEFINES_IMPORT} --cpu=Cortex-M33
    -I ${SdkRootDirPath}/middleware/tfm/tf-m/platform/ext/target/nxp/${board}/partition
    -I ${SdkRootDirPath}/middleware/tfm/tf-m/platform/ext/common
    ${SdkRootDirPath}/middleware/tfm/tf-m/platform/ext/target/nxp/common/iar/tfm_common_s.icf
    --silent --preprocess=ns ${SdkRootDirPath}/middleware/tfm/tf-m/platform/ext/target/nxp/common/iar/tfm_common_s_pre.icf
)

mcux_add_custom_command(
    TOOLCHAINS mdk
    BUILD_EVENT PRE_BUILD
    BUILD_COMMAND ${CC} -D${device}${core_id_suffix_name}_SERIES ${TFM_LINKER_DEFINES_IMPORT} --target=arm-arm-none-eabi -march=armv8-m.main -E -P -xc
    -I ${SdkRootDirPath}/middleware/tfm/tf-m/platform/ext/target/nxp/${board}/partition
    -I ${SdkRootDirPath}/middleware/tfm/tf-m/platform/ext/common
    ${SdkRootDirPath}/middleware/tfm/tf-m/platform/ext/target/nxp/common/armclang/tfm_common_s.sct
    -o ${SdkRootDirPath}/middleware/tfm/tf-m/platform/ext/target/nxp/common/armclang/tfm_common_s_pre.sct
)

# Add preprocessed TF-M linker files
mcux_add_armgcc_linker_script(
    BASE_PATH ${SdkRootDirPath}
    TARGETS debug release
    LINKER middleware/tfm/tf-m/platform/ext/target/nxp/common/armgcc/tfm_common_s_pre.ld
)

mcux_add_iar_linker_script(
    BASE_PATH ${SdkRootDirPath}
    TARGETS debug release
    LINKER middleware/tfm/tf-m/platform/ext/target/nxp/common/iar/tfm_common_s_pre.icf
)

mcux_add_mdk_linker_script(
    BASE_PATH ${SdkRootDirPath}
    TARGETS debug release
    LINKER middleware/tfm/tf-m/platform/ext/target/nxp/common/armclang/tfm_common_s_pre.sct
)

# add tfm_s_crypto_clients lib
mcux_add_include(
    INCLUDES 
	../tfm_s_crypto_clients
)

# add tfm_s_crypto_clients lib
mcux_add_library(
    BASE_PATH ${APPLICATION_BINARY_DIR}
    LIBS 
	     "../tfm_s_crypto_clients/${CONFIG_TOOLCHAIN}/tfm_s_crypto_clients${core_id_suffix_name}.lib"
    TOOLCHAINS iar armgcc mdk
    GENERATED TRUE
)

mcux_convert_binary(BINARY ${APPLICATION_BINARY_DIR}/${MCUX_SDK_PROJECT_NAME}.bin)
