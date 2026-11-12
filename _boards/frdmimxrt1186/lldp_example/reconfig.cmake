# Board build settings of the lldpd example (included by the example's
# CMakeLists.txt).
#
# Heap used by lldpd (C library malloc): neighbors, PDUs, strings.  This is
# NOT the FreeRTOS heap (configTOTAL_HEAP_SIZE in prj.conf, task stacks only).
# 32 KB is enough for 2 ports with a few neighbors each; raise it for more
# neighbors (each neighbor needs a few hundred bytes).
mcux_add_configuration(
    LD "-Xlinker --defsym=__heap_size__=0x8000"
)
# Main (interrupt) stack; task stacks are separate (see lldpd_freertos.c).
# armgcc only (GCC linker option): example.yml lists armgcc as the supported toolchain.
mcux_add_armgcc_configuration(
    LD "-Xlinker --defsym=__stack_size__=0x2000"
)

# LLDP_DBG_SUPPORT_VAL: 0 = off, 1 = verbose NETC traces + PHY scan/statistics
set(LLDP_DBG_SUPPORT_VAL 0)

# The lldpcli shell is selected with CONFIG_LLDP_SHELL_SUPPORT in prj.conf (Kconfig).

# NETC: BOARD_NETC_Init() in board.c is built when SDK_NETC_USED is set;
# FSL_ETH_ENABLE_CACHE_CONTROL lets the NETC driver clean/invalidate the cache.
mcux_add_macro(
    CC "-DSDK_NETC_USED=1 -DPRINTF_ADVANCED_ENABLE=0 -DFSL_ETH_ENABLE_CACHE_CONTROL=1 -DLLDP_DBG_SUPPORT=${LLDP_DBG_SUPPORT_VAL}"
)

include(${CMAKE_CURRENT_LIST_DIR}/${core_id}/reconfig.cmake OPTIONAL)

