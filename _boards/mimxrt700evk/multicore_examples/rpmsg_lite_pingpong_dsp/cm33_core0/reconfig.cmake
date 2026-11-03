#
# Copyright 2025-2026 NXP
#
# SPDX-License-Identifier: BSD-3-Clause

mcux_add_source(
    BASE_PATH ${SdkRootDirPath}/${board_root}/${board}/multicore_examples/rpmsg_lite_pingpong_dsp/hifi4/binary/
    SOURCES dsp_literal_release.bin
            dsp_text_release.bin
            dsp_data_release.bin
)

mcux_add_include(
    BASE_PATH ${SdkRootDirPath}/${board_root}/${board}/multicore_examples/rpmsg_lite_pingpong_dsp/hifi4/binary/
    INCLUDES ./
)

mcux_add_macro(
    CC "-DCORE1_IMAGE_COPY_TO_RAM=1"
    TOOLCHAINS armgcc iar mdk
)

mcux_add_iar_configuration(
    LD "--image_input=${SdkRootDirPath}/${board_root}/${board}/multicore_examples/rpmsg_lite_pingpong_dsp/hifi4/binary/dsp_literal_release.bin,__dsp_literal_bin,__dsp_literal_section,4\
        --keep=__dsp_literal_bin\
        --image_input=${SdkRootDirPath}/${board_root}/${board}/multicore_examples/rpmsg_lite_pingpong_dsp/hifi4/binary/dsp_text_release.bin,__dsp_text_bin,__dsp_text_section,4\
        --keep=__dsp_text_bin\
        --image_input=${SdkRootDirPath}/${board_root}/${board}/multicore_examples/rpmsg_lite_pingpong_dsp/hifi4/binary/dsp_data_release.bin,__dsp_data_bin,__dsp_data_section,4\
        --keep=__dsp_data_bin"
)

foreach(segment IN ITEMS literal text data)
    mcux_add_binary_dependency(
        BINARY ${SdkRootDirPath}/${board_root}/${board}/multicore_examples/rpmsg_lite_pingpong_dsp/hifi4/binary/dsp_${segment}_release.bin
        SOURCES ${SdkRootDirPath}/${board_root}/${board}/dsp_examples/incbin_cm33_core0.S
    )
endforeach()
