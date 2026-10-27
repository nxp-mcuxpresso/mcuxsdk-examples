cmake_minimum_required(VERSION 3.22.0)

include(${SdkRootDirPath}/cmake/extension/mcux.cmake)

project(psa_spake2p LANGUAGES C CXX ASM PROJECT_BOARD_PORT_PATH ${board_root}/${board}/mbedtls_examples/psa_spake2p)

include(${SdkRootDirPath}/CMakeLists.txt)
mcux_add_source(
    BASE_PATH ${SdkRootDirPath}
    SOURCES examples/mbedtls_examples/psa_spake2p/psa_spake2p.c
)

mcux_add_include(
    BASE_PATH ${SdkRootDirPath}
    INCLUDES ${board_root}/${board}/mbedtls_examples/psa_spake2p
             ${board_root}/${board}/mbedtls_examples/psa_spake2p/${core_id}
)

# The PSA core keeps key slots and two full SPAKE2+ operations live at once, on
# top of the mcuxClSession CPU/PKC workareas, so the defaults are not enough.
mcux_add_linker_symbol(
    SYMBOLS "__stack_size__=0x8000\
             __heap_size__=0x4000"
)
include(${SdkRootDirPath}/${board_root}/${board}/mbedtls_examples/psa_spake2p/reconfig.cmake OPTIONAL)

mcux_convert_binary(BINARY ${APPLICATION_BINARY_DIR}/${MCUX_SDK_PROJECT_NAME}.bin)

mcux_add_macro(
    TOOLCHAINS iar
    "-DSDK_DEBUGCONSOLE_UART"
)

mcux_add_macro(
    TOOLCHAINS mdk
    "-DSDK_DEBUGCONSOLE_UART"
)
