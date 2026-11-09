
cmake_minimum_required(VERSION 3.22.0)

include(${SdkRootDirPath}/cmake/extension/mcux.cmake)

project(soem_servo_motor_freertos LANGUAGES C CXX ASM PROJECT_BOARD_PORT_PATH ${board_root}/${board}/soem_examples/soem_servo_motor/)

include(${SdkRootDirPath}/CMakeLists.txt)
mcux_add_source(
    BASE_PATH ${SdkRootDirPath}
    SOURCES examples/soem_examples/soem_servo_motor/freertos/soem_servo_motor.c
    SOURCES examples/soem_examples/soem_servo_motor/traj_planner/axis_nc.c
    SOURCES examples/soem_examples/soem_servo_motor/traj_planner/axis_nc.h
    SOURCES examples/soem_examples/soem_servo_motor/traj_planner/trapezoidal_profile.c
    SOURCES examples/soem_examples/soem_servo_motor/traj_planner/trapezoidal_profile.h
    SOURCES examples/soem_examples/soem_servo_motor/servo_devices/asda_b3.c
    SOURCES examples/soem_examples/soem_servo_motor/servo_devices/asda_b3.h

    SOURCES examples/soem_examples/soem_servo_motor/servo_devices/hcfa_x3e.c
    SOURCES examples/soem_examples/soem_servo_motor/servo_devices/hcfa_x3e.h
    SOURCES examples/soem_examples/soem_servo_motor/servo_devices/Inovance_sv680.c
    SOURCES examples/soem_examples/soem_servo_motor/servo_devices/Inovance_sv680.h
    SOURCES examples/soem_examples/soem_servo_motor/servo_devices/nxp_servo.c
    SOURCES examples/soem_examples/soem_servo_motor/servo_devices/nxp_servo.h
    SOURCES examples/soem_examples/soem_servo_motor/cia402.c
    SOURCES examples/soem_examples/soem_servo_motor/cia402.h
    SOURCES examples/soem_examples/soem_servo_motor/servo.c
    SOURCES examples/soem_examples/soem_servo_motor/servo.h
    SOURCES examples/soem_examples/soem_servo_motor/err_def.h
)

mcux_add_macro(
    CC "-DEC_MAXSLAVE=8"
)

mcux_add_include(
    BASE_PATH ${SdkRootDirPath}
    INCLUDES examples/soem_examples/soem_servo_motor/
    INCLUDES examples/soem_examples/soem_servo_motor/freertos
    INCLUDES examples/soem_examples/soem_servo_motor/traj_planner/
    INCLUDES examples/soem_examples/soem_servo_motor/servo_devices/
)

include(${SdkRootDirPath}/${board_root}/${board}/soem_examples/soem_servo_motor/reconfig.cmake OPTIONAL)
include(${SdkRootDirPath}/${board_root}/${board}/soem_examples/soem_servo_motor/freertos/reconfig.cmake OPTIONAL)
include(${SdkRootDirPath}/${board_root}/${board}/soem_examples/soem_servo_motor/freertos/${core_id}/reconfig.cmake OPTIONAL)

mcux_convert_binary(BINARY ${APPLICATION_BINARY_DIR}/${MCUX_SDK_PROJECT_NAME}.bin)