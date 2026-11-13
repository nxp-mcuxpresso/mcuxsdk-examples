# board+application specific cmake

mcux_add_macro(
    CC "-DSD_CARD_ENABLED \
    -DOPENH264"
)

mcux_add_armgcc_configuration(
    LD "-Xlinker --defsym=__heap_size__=0x600000"
)