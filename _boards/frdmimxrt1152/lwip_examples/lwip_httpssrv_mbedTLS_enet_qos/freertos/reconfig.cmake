include(${CMAKE_CURRENT_LIST_DIR}/../../common/enet_qos/reconfig.cmake)

mcux_add_mcux_configuration(
  LD "-Xlinker --defsym=__heap_size__=110000&&region=SRAM_OC2&&location=Post_Data\
      -Xlinker --defsym=__stack_size__=1000&&region=SRAM_OC2&&location=End"
)
