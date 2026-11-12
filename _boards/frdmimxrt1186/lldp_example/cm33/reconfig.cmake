# Core specific build settings of the lldpd example (CM33).
#
# Boot header: since SDK 26.12 the board default for the flexspi_nor_* configs
# is XIP_BOOT_HEADER_ENABLE=0 (see _boards/frdmimxrt1186/cm33/setting.cmake).
# The ROM boot loader needs the FCB, XMCD and container from the boot header to
# set up the FlexSPI flash and start the image.  Without it the image never
# runs (no output, main() is not reached).  Every example that is booted from
# flash must switch it on again, like demo_apps/hello_world does.
mcux_remove_configuration(
    TARGETS flexspi_nor_debug flexspi_nor_release
    CC "-DXIP_BOOT_HEADER_ENABLE=0"
)

mcux_remove_mdk_configuration(
    TARGETS flexspi_nor_debug flexspi_nor_release
    LD "--predefine=\"-DXIP_BOOT_HEADER_ENABLE=0\""
)

mcux_add_configuration(
    TARGETS flexspi_nor_debug flexspi_nor_release
    CC "-DXIP_BOOT_HEADER_ENABLE=1"
)

mcux_add_mdk_configuration(
    TARGETS flexspi_nor_debug flexspi_nor_release
    LD "--predefine=\"-DXIP_BOOT_HEADER_ENABLE=1\""
)
