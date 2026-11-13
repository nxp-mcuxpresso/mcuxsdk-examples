# board+application specific cmake

# middleware.flexgpu adds -ffreestanding to all flags, which breaks the TFLite-Micro C++ build;
# the flexgpu sources are plain C, so remove it from the C++ flags.
mcux_remove_armgcc_configuration(
    CX "-ffreestanding"
)

# Camera device and receiver handles (ISI + OV5640)
mcux_add_source(
    BASE_PATH ${CMAKE_CURRENT_LIST_DIR}/../..
    SOURCES drivers/camera_config.c
)

# Neutron NPU firmware blob (_binary_NeutronFirmware_elf_start/_end)
mcux_add_source(
    BASE_PATH ${SdkRootDirPath}
    SOURCES examples/eiq_examples/common/risc-v/riscv_elf.S
    TOOLCHAINS mdk armgcc mcux
)

# Compile macros of the SDK Neutron examples for this board
mcux_add_macro(
    CC "-DSDK_I2C_BASED_COMPONENT_USED=1 -DSDK_DEBUGCONSOLE_UART -DARM_MATH_CM85 -D__FPU_PRESENT=1 \
    -DconfigGENERATE_RUN_TIME_STATS=1 -DHAL_TIMER_PRECISION_1_US"
    CX "-DSDK_I2C_BASED_COMPONENT_USED=1 -DSDK_DEBUGCONSOLE_UART -DARM_MATH_CM85 -D__FPU_PRESENT=1 \
    -DconfigGENERATE_RUN_TIME_STATS=1 -DHAL_TIMER_PRECISION_1_US"
)
