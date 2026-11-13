# board+application specific cmake

mcux_add_macro(
    CC "-DRTOS_HEAP_SIZE=4000"
)

#increase __ncache_size__
mcux_add_armgcc_configuration(
  LD "-Xlinker --defsym=__ncache_size__=0x02000000"
)
