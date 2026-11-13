# board+application specific cmake
mcux_add_macro(
    CC "-DRTOS_HEAP_SIZE=3500 \
    -DconfigGENERATE_RUN_TIME_STATS=1 \
    -DENABLE_WIFI=1"
    CX "DconfigGENERATE_RUN_TIME_STATS=1"
)
