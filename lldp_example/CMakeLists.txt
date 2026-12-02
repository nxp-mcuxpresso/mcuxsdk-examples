# Copyright 2026 NXP
#
# SPDX-License-Identifier: BSD-3-Clause

cmake_minimum_required(VERSION 3.22.0)

include(${SdkRootDirPath}/cmake/extension/mcux.cmake)

project(lldpd_freertos
    LANGUAGES C ASM
    PROJECT_BOARD_PORT_PATH ${board_root}/${board}/lldp_example
)

include(${SdkRootDirPath}/CMakeLists.txt)

# ---------------------------------------------------------------------------
# lldpd FreeRTOS example - build description (MCUX SDK, CMake)
#
# Layers:  this application  ->  middleware/lldpd (liblldp_app.a)
#          ->  hardware layer lldp_oshw_netc.c (compiled here, needs SDK headers)
# ---------------------------------------------------------------------------

# Application sources (compiled with the full SDK include path):
#   lldpd_freertos.c    main(), tasks, log callback, fault handlers
#   lldp_event.c        FreeRTOS hooks of the PAL (tick, delay, mutex)
#   lldp_oshw.h         hardware API (header only)
#   lldp_oshw_netc.c    hardware layer: NETC switch, endpoint, PHYs
#   lldp_priv_stubs.c   link-time stubs for OS services, time(NULL) source
mcux_add_source(
    BASE_PATH ${SdkRootDirPath}
    SOURCES
        examples/lldp_example/lldpd_freertos.c
        examples/lldp_example/lldp_event.c
        examples/lldp_example/lldp_oshw.h
        examples/lldp_example/lldp_oshw_netc.c
        examples/lldp_example/lldp_priv_stubs.c
)

# lldpcli-like shell (lldp_shell.c).  CONFIG_LLDP_SHELL_SUPPORT comes from
# Kconfig / prj.conf; the macro LLDP_SHELL_SUPPORT tells lldpd_freertos.c
# whether to create the shell task.
if(CONFIG_LLDP_SHELL_SUPPORT)
    set(LLDP_SHELL_SUPPORT_VAL 1)
    mcux_add_source(
        BASE_PATH ${SdkRootDirPath}
        SOURCES
            examples/lldp_example/lldp_shell.c
    )
else()
    set(LLDP_SHELL_SUPPORT_VAL 0)
endif()
mcux_add_macro(CC "-DLLDP_SHELL_SUPPORT=${LLDP_SHELL_SUPPORT_VAL}")

mcux_add_include(
    BASE_PATH ${SdkRootDirPath}
    INCLUDES
        examples/lldp_example/
        ${board_root}/${board}/lldp_example/
)

# Include path of the lldpd headers, needed by the application files that use
# lldpd data (lldp_priv_stubs.c, lldp_shell.c, lldpd_freertos.c).  The compat
# directory comes first so its stub headers win (see middleware README).
# Compile definitions must match the ones of liblldp_app.a:
#   HAVE_CONFIG_H, NDEBUG, ENABLE_LLDP, FREERTOS_PAL
# PRINTF_ADVANCED_ENABLE=0 keeps the SDK PRINTF small.
set(LLDPD_ROOT "${SdkRootDirPath}/middleware/lldpd")

# Plain CMake, not mcux_add_include(): west export_app copies only the top-level
# files of an include directory, so the compat/sys, compat/net, ... stub headers
# would be lost and src/compat would be renamed.
target_include_directories(${MCUX_SDK_PROJECT_NAME} PRIVATE
    ${LLDPD_ROOT}/freertos/pal/compat
    ${LLDPD_ROOT}/freertos/module/lldp_pal
    ${LLDPD_ROOT}/src
    ${LLDPD_ROOT}/src/daemon
    ${LLDPD_ROOT}/src/compat
)

mcux_add_macro(CC "-DHAVE_CONFIG_H=1 -DNDEBUG -DENABLE_LLDP=1 -DFREERTOS_PAL=1 -DPRINTF_ADVANCED_ENABLE=0")

# Directories the library needs for lldp_oshw.h and lldp_board_config.h.
# (liblldp_app.a must not see MCUX SDK headers; see middleware CMakeLists.txt.)
set(LLDP_APP_INCLUDE_DIRS
    ${SdkRootDirPath}/examples/lldp_example/
    ${SdkRootDirPath}/${board_root}/${board}/lldp_example
)

add_subdirectory(${LLDPD_ROOT} ${CMAKE_BINARY_DIR}/lldpd)

# liblldp_app.a is a plain CMake library, so by default it does not get the CPU/FPU
# options of the SDK project target and the link fails ("uses VFP register
# arguments, ... does not").  Register it with the SDK target-scoped flag engine so
# it is built with the same options as the application.  If the engine (or the
# function) is not available, set the CPU/FPU options directly (CM33, armgcc).
if(COMMAND _mcux_register_compile_target AND MCUX_USE_TARGET_SCOPED_FLAGS)
    _mcux_register_compile_target(lldp_app)
elseif(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_compile_options(lldp_app PRIVATE
        -mcpu=cortex-m33 -mthumb -mfloat-abi=hard -mfpu=fpv5-sp-d16)
endif()
target_link_libraries(${MCUX_SDK_PROJECT_NAME} PRIVATE lldp_app)

# Board settings: heap / stack sizes, NETC macros, LLDP_DBG_SUPPORT.
include(${SdkRootDirPath}/${board_root}/${board}/lldp_example/reconfig.cmake OPTIONAL)

mcux_convert_binary(BINARY ${APPLICATION_BINARY_DIR}/${MCUX_SDK_PROJECT_NAME}.bin)
