#
# Copyright 2024 NXP
#
# SPDX-License-Identifier: BSD-3-Clause

cmake_minimum_required(VERSION 3.22.0)

include(${SdkRootDirPath}/cmake/extension/mcux.cmake)

project(wifi_secure_enterprise LANGUAGES C CXX ASM PROJECT_BOARD_PORT_PATH ${board_root}/${board}/wifi_examples/wifi_secure_enterprise)

include(${SdkRootDirPath}/CMakeLists.txt)
mcux_add_source(
    BASE_PATH ${SdkRootDirPath}
    SOURCES middleware/wifi_nxp/example/wifi_secure_enterprise/main.c
)

mcux_add_include(
    BASE_PATH ${SdkRootDirPath}
    INCLUDES middleware/wifi_nxp/example/wifi_secure_enterprise
)

mcux_add_iar_configuration(
	CC "--dlib_config full\
		--no_inline"
	CX "--no_clustering"
	LD "--semihosting"
)

if(${CONFIG_TOOLCHAIN} STREQUAL "iar")
if(EXISTS "${SdkRootDirPath}/middleware/mbedtls/library/ssl_tls13_generic.c")
    set_source_files_properties(
        ${SdkRootDirPath}/middleware/mbedtls/library/ssl_tls13_generic.c
        PROPERTIES
        COMPILE_OPTIONS "--diag_suppress=Pe550"
    )
endif()
endif()

include(${SdkRootDirPath}/${board_root}/${board}/wifi_examples/wifi_secure_enterprise/reconfig.cmake OPTIONAL)

mcux_convert_binary(BINARY ${APPLICATION_BINARY_DIR}/${MCUX_SDK_PROJECT_NAME}.bin)