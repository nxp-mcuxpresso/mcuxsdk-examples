# The MIMXRT1152 flexspi_nor device linker script derives the non-cacheable
# region from rpmsg_sh_mem, which is zero-length unless __use_shmem__ is
# defined. That leaves __NCACHE_REGION_SIZE at 0, so BOARD_ConfigMPU() never
# establishes a non-cacheable MPU region for the ENET_1G DMA descriptors.
# Swap in a board linker script that defines a real NCACHE region and, per
# errata ERR050396 (ENET DMA must not write to CM7 TCM), keeps all
# DMA-written memory in OCRAM: NCACHE region in the top 256 KB of OCRAM2
# (0x20300000), .bss with the ENET_1G RX/TX data buffers in OCRAM1
# (0x20240000). The heap stays in DTCM because this example uses static
# buffers only and never allocates DMA memory.
# Paths are spelled out in full (no helper variable) because the SDK
# packaging tool parses LINKER arguments textually and only expands the
# standard ${board_root} / ${board} / ${device_root} variables.

mcux_remove_armgcc_linker_script(
  CONFIGS flexspi_nor_debug flexspi_nor_release
  BASE_PATH ${SdkRootDirPath}
  LINKER ${device_root}/RT/RT1150/MIMXRT1152/gcc/MIMXRT1152xxxxx_flexspi_nor.ld)
mcux_add_armgcc_linker_script(
  CONFIGS flexspi_nor_debug flexspi_nor_release
  BASE_PATH ${SdkRootDirPath}
  LINKER ${board_root}/${board}/driver_examples/enet_1g/linker/MIMXRT1152xxxxx_flexspi_nor_ncache.ld)

mcux_remove_iar_linker_script(
  CONFIGS flexspi_nor_debug flexspi_nor_release
  BASE_PATH ${SdkRootDirPath}
  LINKER ${device_root}/RT/RT1150/MIMXRT1152/iar/MIMXRT1152xxxxx_flexspi_nor.icf)
mcux_add_iar_linker_script(
  CONFIGS flexspi_nor_debug flexspi_nor_release
  BASE_PATH ${SdkRootDirPath}
  LINKER ${board_root}/${board}/driver_examples/enet_1g/linker/MIMXRT1152xxxxx_flexspi_nor_ncache.icf)

mcux_remove_mdk_linker_script(
  CONFIGS flexspi_nor_debug flexspi_nor_release
  BASE_PATH ${SdkRootDirPath}
  LINKER ${device_root}/RT/RT1150/MIMXRT1152/arm/MIMXRT1152xxxxx_flexspi_nor.scf)
mcux_add_mdk_linker_script(
  CONFIGS flexspi_nor_debug flexspi_nor_release
  BASE_PATH ${SdkRootDirPath}
  LINKER ${board_root}/${board}/driver_examples/enet_1g/linker/MIMXRT1152xxxxx_flexspi_nor_ncache.scf)
