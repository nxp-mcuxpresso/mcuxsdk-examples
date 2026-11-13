# board+application specific cmake
mcux_add_macro(
    CC "-DOPENH264 \
    -DRTOS_HEAP_SIZE=10240 \
    -DconfigGENERATE_RUN_TIME_STATS=1 \
    -DENABLE_ETHERNET_PHY \
    -DFSL_SDK_ENABLE_DRIVER_CACHE_CONTROL=1 \
    -DUSE_RTOS=1"
    CX "DconfigGENERATE_RUN_TIME_STATS=1"
)

mcux_add_include(
    BASE_PATH ${SdkRootDirPath}
    INCLUDES rtos/freertos/lab-project-freertos-posix-upstream/FreeRTOS-Plus-POSIX/include
             rtos/freertos/lab-project-freertos-posix-upstream/FreeRTOS-Plus-POSIX/include/portable
             rtos/freertos/lab-project-freertos-posix/FreeRTOS-Plus-POSIX/include/portable/nxp
             rtos/freertos/lab-project-freertos-posix-upstream/include
             rtos/freertos/lab-project-freertos-posix-upstream/include/private
)
