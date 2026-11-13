# board+application specific cmake

# middleware.flexgpu adds -ffreestanding to all flags, which breaks the TFLite-Micro C++ build;
# the flexgpu sources are plain C, so remove it from the C++ flags.
mcux_remove_armgcc_configuration(
    CX "-ffreestanding"
)

# Neutron NPU firmware blob (_binary_NeutronFirmware_elf_start/_end)
mcux_add_source(
    BASE_PATH ${SdkRootDirPath}
    SOURCES examples/eiq_examples/common/risc-v/riscv_elf.S
    TOOLCHAINS mdk armgcc mcux
)

# Compile macros of the SDK Neutron examples for this board
mcux_add_macro(
    CC "-DSDK_DEBUGCONSOLE_UART -DARM_MATH_CM85 -D__FPU_PRESENT=1"
    CX "-DSDK_DEBUGCONSOLE_UART -DARM_MATH_CM85 -D__FPU_PRESENT=1"
)
