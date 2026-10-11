cmake_minimum_required(VERSION 3.30.0)

include(${SdkRootDirPath}/cmake/extension/mcux.cmake)

project(el2go_agent_ns LANGUAGES C CXX ASM PROJECT_BOARD_PORT_PATH ${board_root}/${board}/el2go_examples/el2go_agent/el2go_agent_ns)

include(${SdkRootDirPath}/CMakeLists.txt)
include(${SdkRootDirPath}/${board_root}/${board}/el2go_examples/reconfig.cmake OPTIONAL)
include(${SdkRootDirPath}/${board_root}/${board}/el2go_examples/el2go_agent/el2go_agent_ns/reconfig.cmake OPTIONAL)

mcux_add_source(
    BASE_PATH ${SdkRootDirPath}
    SOURCES examples/el2go_examples/common/freertos/core_mqtt_config.h
            examples/el2go_examples/common/freertos/hooks.c
            examples/el2go_examples/common/wifi/lwipopts.h
            examples/el2go_examples/common/wifi/lwippools.h
            examples/el2go_examples/common/wifi/wifi_config.h
            middleware/nxp_iot_agent/ex/src/iot_agent_demo.c
            middleware/nxp_iot_agent/port/el2go_mbedtls4x_user_config.h
            middleware/nxp_iot_agent/port/tf_psa_crypto_config/crypto_config_user_x509_common.h
            middleware/nxp_iot_agent/port/tf_psa_crypto_config/crypto_config_user_common.h
            middleware/nxp_iot_agent/port/tf_psa_crypto_config/crypto_config_user_freertos.h
)

mcux_add_include(
    BASE_PATH ${SdkRootDirPath}
    INCLUDES ${board_root}/${board}
             examples/el2go_examples/common/freertos
             examples/el2go_examples/common/wifi
             middleware/nxp_iot_agent/port
             middleware/nxp_iot_agent/port/tf_psa_crypto_config
)

mcux_add_macro(
    CC "TF_PSA_CRYPTO_USER_CONFIG_FILE=\\\"crypto_config_user_freertos.h\\\"\
        "
)

mcux_add_macro(
    CC "AX_EMBEDDED=1\
        MBEDTLS_USER_CONFIG_FILE=\\\"el2go_mbedtls4x_user_config.h\\\"\
        NXP_IOT_AGENT_USE_COREJSON\
        NXP_IOT_AGENT_USE_MBEDTLS_TRANSPORT_FOR_MQTT\
        PRINTF_ADVANCED_ENABLE=1\
        USE_RTOS=1"
)

mcux_add_iar_configuration(
    CC "--no_inline\
        --diag_suppress=Pa084,Pe188,Pe546"
)

mcux_add_mdk_configuration(
    CC "-Wno-typedef-redefinition -Wno-parentheses-equality"
    LD "--library_type=microlib"
)

# Add TF-M S import library
mcux_add_library(
    BASE_PATH ${APPLICATION_BINARY_DIR}
    LIBS "../el2go_agent_s/${CONFIG_TOOLCHAIN}/el2go_agent_s_CMSE_lib.o"
    TOOLCHAINS armgcc iar mdk
    GENERATED TRUE
)

mcux_convert_binary(BINARY ${APPLICATION_BINARY_DIR}/${MCUX_SDK_PROJECT_NAME}.bin)