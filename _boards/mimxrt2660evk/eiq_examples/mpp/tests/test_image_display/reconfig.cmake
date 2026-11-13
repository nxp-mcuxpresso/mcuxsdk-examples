# board+application specific cmake

# middleware.flexgpu adds -ffreestanding, which breaks the C++ build
mcux_remove_armgcc_configuration(
    CX "-ffreestanding"
)

# Static test image header
mcux_add_source(
    BASE_PATH ${SdkRootDirPath}
    SOURCES middleware/eiq/mpp/images/skigirl_COCO_160_128_rgb565.h
)

mcux_add_include(
    BASE_PATH ${SdkRootDirPath}
    INCLUDES middleware/eiq/mpp/images/
)

# Compile macros of the SDK examples for this board
mcux_add_macro(
    CC "-DSDK_I2C_BASED_COMPONENT_USED=1 -DSDK_DEBUGCONSOLE_UART -DARM_MATH_CM85 -D__FPU_PRESENT=1"
    CX "-DSDK_I2C_BASED_COMPONENT_USED=1 -DSDK_DEBUGCONSOLE_UART -DARM_MATH_CM85 -D__FPU_PRESENT=1"
)
