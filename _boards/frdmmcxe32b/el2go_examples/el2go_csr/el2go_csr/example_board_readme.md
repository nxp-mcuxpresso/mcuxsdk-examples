Hardware requirements
====================

- USB-C cable
- FRDM-MCXE32B board
- Personal Computer

Board settings
=============

No special settings are required.

**Note:** MCXE32B requires hardware ISP entry or a connected debugger for ISP mode. Software-only ISP mode entry via debug mailbox is not supported on this device.

Recommended Flash Addresses for CSR operations
=============================================

First, it should be noted that these recommendations are not mandatory, and other Flash or RAM address locations may also be used. However, using different locations may result in conflicts with reserved memory addresses, such as those used by littleFS or the HSEB firmware.

The table below lists example flash memory addresses where the CSR and X.509 certificate can be stored and where the littleFS configuration and HSEB firmware are located:

| Module | Start Address | Size |
|--------------|-------------|-------------|
| `littleFS` | 0x10000000 | 8 kB * 8 |
| `CSR generation` | 0x10014800 | CSR_SIZE |
| `X.509 certificate storage` | 0x10015000 | X509_SIZE |
| `Configuration Block` | 0x10015F80 | CONFIG_BLOCK_SIZE |
| `APP Status Code` | 0x10015FFC | 4 |
| `HSEB FW` | 0x10016000 | 8 kB * 5 |

The CSR_SIZE and X509_SIZE values depend on the specific CSR and certificate implementations used in your application. There is no dedicated memory section for the Configuration Block and the APP status code in the linker files. On this platform it has been decided to use the last `4096 bytes` of the internal data flash for this purpose. The CONFIG_BLOCK_SIZE value depends on the specific configuration requirements of your application. However, the maximum allowed CONFIG_BLOCK_SIZE is `124 bytes`. Furthermore, it is important to note that the ITS (Internal Trusted Storage) is managed by littlefs and is located at the same memory address range. This means that the maximum available space for ITS is `8 kB * 8 = 64 kB` including the introduced overhead by the littleFS file system. This leaves `18433 bytes` of data flash available for further application specific usage. This value can be increased/decreased by adjusting the `BLOCK_COUNT` parameter in the prj.conf file located at `examples/_boards/frdmmcxe32b/el2go_examples/el2go_csr/`

The littleFS and HSEB FW memory sections must not be overwritten by the CSR or X.509 certificate storage locations. The littleFS can be changed in the prj.conf. The information about HSEB FW size can be taken from Reference manual found at the following link: [MCX-E-Series](https://www.nxp.com/products/processors-and-microcontrollers/arm-microcontrollers/general-purpose-mcus/mcx-arm-cortex-m/mcx-e-series-microcontrollers:MCX-E-SERIES).

Platform-Specific Troubleshooting Notes
=======================

HSEB NVM Wipe on Initialization
--------------------------------

By default, the platform initialization performs two wipe operations before the PSA Crypto stack is brought up:

1. **littleFS region erase** - All flash sectors belonging to the littleFS region are erased using `mem_erase_sector()`. This is necessary because the PSA Internal Trusted Storage (ITS) layer stores its key material inside the littleFS filesystem. Erasing the entire region is required because littlefs uses a non-deterministic, wear-leveling block allocator (`lfs_alloc`): each write cycle may place data in a different physical block. There is no reliable way to target only the blocks of a specific ITS file without mounting the filesystem first. Therefore the only safe reset strategy is a full region erase.

2. **HSEB NVM erase** - The `HSE_SRV_ID_ERASE_HSE_NVM_DATA` command is issued to wipe the HSEB NVM key store, ensuring no stale HSE-side key objects remain.

Together these two steps guarantee a clean, consistent key storage state at the start of each run.

This behavior is controlled by the `PLATFORM_SYNC_HSEB_NVM_FLAG` flag defined in `el2go_csr_platform.c`. To disable both wipe operations, change its value to `0`:

```C
#ifndef PLATFORM_SYNC_HSEB_NVM_FLAG
  #define PLATFORM_SYNC_HSEB_NVM_FLAG 0 
#endif
```
