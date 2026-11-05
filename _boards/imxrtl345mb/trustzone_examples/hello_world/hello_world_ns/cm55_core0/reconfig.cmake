# Copyright 2026 NXP
#
# SPDX-License-Identifier: BSD-3-Clause

mcux_add_armgcc_linker_script(
    TARGETS debug release
    BASE_PATH ${SdkRootDirPath}
    LINKER ${device_root}/${soc_portfolio}/${soc_series}/${device}/gcc/${CONFIG_MCUX_TOOLCHAIN_LINKER_DEVICE_PREFIX}_ram_ns.ld
)

# hello_world_tz_<core>.elf: the secure image with the non-secure image added as a
# loadable section, so a single debugger 'load' puts both into the TCMs. Its entry
# point is the secure reset handler. Built after hello_world_s (sysbuild dependency).
if(CONFIG_TOOLCHAIN STREQUAL "armgcc")
    set(_tz_s_elf ${APPLICATION_BINARY_DIR}/../hello_world_s/hello_world_s${core_id_suffix_name}.elf)
    set(_tz_ns_elf ${APPLICATION_BINARY_DIR}/${MCUX_SDK_PROJECT_NAME}.elf)
    set(_tz_ns_bin ${APPLICATION_BINARY_DIR}/${MCUX_SDK_PROJECT_NAME}_tz_payload.bin)
    set(_tz_elf ${APPLICATION_BINARY_DIR}/hello_world_tz${core_id_suffix_name}.elf)
    add_custom_command(TARGET ${MCUX_SDK_PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -O binary ${_tz_ns_elf} ${_tz_ns_bin}
        COMMAND ${CMAKE_OBJCOPY}
                --add-section .ns_image=${_tz_ns_bin}
                --set-section-flags .ns_image=alloc,load,readonly,code,contents
                --change-section-address .ns_image=0x00020000
                ${_tz_s_elf} ${_tz_elf}
        BYPRODUCTS ${_tz_ns_bin} ${_tz_elf}
        COMMENT "Merging secure and non-secure images into hello_world_tz${core_id_suffix_name}.elf"
        VERBATIM
    )
endif()
