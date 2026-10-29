cmake_minimum_required(VERSION 3.22.0)

include(${SdkRootDirPath}/cmake/extension/mcux.cmake)

project(tflm_label_image LANGUAGES C CXX ASM PROJECT_BOARD_PORT_PATH ${board_root}/${board}/eiq_examples/tflm_label_image)

# Benchmark mode: repeat the inference multiple times and report a trimmed-mean
# result (see demo_config.h and main.cpp). Enable from the command line with
# -DBENCHMARK_MODE=ON, or set BENCHMARK_MODE in demo_config.h / board reconfig.cmake.
option(BENCHMARK_MODE "Enable benchmark mode (multi-run inference, trimmed-mean result)" OFF)
if(BENCHMARK_MODE)
  message(STATUS "tflm_label_image: benchmark mode ENABLED")
  mcux_add_macro(CC "-DBENCHMARK_MODE=1" CX "-DBENCHMARK_MODE=1")
endif()

mcux_add_include(
  INCLUDES .
  ../common
  ../common/image
  ../common/tflm/model
  )

mcux_add_source(
  BASE_PATH ${SdkRootDirPath}
  SOURCES examples/eiq_examples/common/tflm/model/get_top_n.cpp
  examples/eiq_examples/common/tflm/model/get_top_n.h
  examples/eiq_examples/common/tflm/model.cpp
  examples/eiq_examples/common/tflm/model/model.h
  examples/eiq_examples/common/tflm/demo_info.cpp
  examples/eiq_examples/common/sys_info/sys_info.c
  examples/eiq_examples/common/sys_info/sys_info.h
  examples/eiq_examples/common/demo_info.h
  examples/eiq_examples/common/timer.h
  examples/eiq_examples/common/timer.c

  examples/eiq_examples/tflm_label_image/main.cpp

  examples/eiq_examples/common/board_init.h
  examples/eiq_examples/common/image/image.h
  examples/eiq_examples/common/image/image_decode_raw.c
  examples/eiq_examples/common/image/image_utils.h
  examples/eiq_examples/common/image/image_load.c

  examples/eiq_examples/tflm_label_image/image_data.h
  examples/eiq_examples/tflm_label_image/labels.h
  examples/eiq_examples/tflm_label_image/stopwatch.bmp
  examples/eiq_examples/tflm_label_image/demo_config.h
  examples/eiq_examples/common/tflm/model/output_postproc.h
  examples/eiq_examples/common/tflm/model/output_postproc.cpp
  )

include(${SdkRootDirPath}/CMakeLists.txt)
include(${SdkRootDirPath}/${board_root}/${board}/eiq_examples/tflm_label_image/reconfig.cmake OPTIONAL)

mcux_add_mdk_configuration(LD "--library_type=standardlib")
mcux_convert_binary(BINARY ${APPLICATION_BINARY_DIR}/${MCUX_SDK_PROJECT_NAME}.bin)
