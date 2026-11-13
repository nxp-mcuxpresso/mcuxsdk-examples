# board+application specific cmake

# middleware.flexgpu adds -ffreestanding, which breaks the C++ build
mcux_remove_armgcc_configuration(
    CX "-ffreestanding"
)

# Neutron NPU firmware blob
mcux_add_source(
    BASE_PATH ${SdkRootDirPath}
    SOURCES examples/eiq_examples/common/risc-v/riscv_elf.S
    TOOLCHAINS mdk armgcc mcux
)

# Static test image header
mcux_add_source(
    BASE_PATH ${SdkRootDirPath}
    SOURCES middleware/eiq/mpp/images/skigirl_COCO_160_128_rgb.h
)

mcux_add_include(
    BASE_PATH ${SdkRootDirPath}
    INCLUDES middleware/eiq/mpp/images/
)

# Compile macros of the SDK Neutron examples for this board
mcux_add_macro(
    CC "-DSDK_I2C_BASED_COMPONENT_USED=1 -DSDK_DEBUGCONSOLE_UART -DARM_MATH_CM85 -D__FPU_PRESENT=1"
    CX "-DSDK_I2C_BASED_COMPONENT_USED=1 -DSDK_DEBUGCONSOLE_UART -DARM_MATH_CM85 -D__FPU_PRESENT=1"
)
