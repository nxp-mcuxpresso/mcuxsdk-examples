Hardware requirements
=====================
- Micro USB cable
- MIMX8MN6-EVK  board
- J-Link Debug Probe (standalone debugger flow only)
- 12V power supply
- Personal Computer

Board settings
============
No special settings are required.

The standalone debugger flow below requires exclusive access to the resources
used by this example. Flash and DDR targets are not supported.

When starting the TCM image from U-Boot, first grant the M-core permission to
configure RDC as described below. Boot firmware may assign resources to the
A-core; do not run Linux or another application using GPIO1, SEMA42 gate 0, or
the tested OCRAM region concurrently.

Prepare the Demo
===============
1.  Connect 12V power supply and J-Link Debug Probe to the board, switch SW101 to power on the board
2.  Connect a USB cable between the host PC and the J901 USB port on the target board.
3.  Open a serial terminal with the following settings:
    - 115200 baud rate
    - 8 data bits
    - No parity
    - One stop bit
    - No flow control
4.  Download the program to the target board.
5.  Launch the debugger in your IDE to begin running the demo.

RDC permissions when boot firmware is running
============================================
The M-core uses Domain 1 and must be able to write RDC configuration registers
to set up the peripheral and memory tests and recover from their intentional
access faults. Being allowed to read RDC is not sufficient.

RDC itself is peripheral 29. Its PDAP register address is:

```
0x303d0000 + 0x400 + 29 * 4 = 0x303d0474
```

Each domain has a write bit followed by a read bit:

| Domain | Write bit | Read bit | Policy 0x0b | Policy 0x0f |
|--------|-----------|----------|-------------|-------------|
| 0      | 0         | 1        | Read/write  | Read/write  |
| 1      | 2         | 3        | Read only   | Read/write  |
| 2      | 4         | 5        | No access   | No access   |
| 3      | 6         | 7        | No access   | No access   |

The tested BL31/U-Boot configuration sets this register to `0x0000000b`.
For this specific initial policy, `mw.l 303d0474 f` writes one 32-bit value,
`0x0000000f`, adding Domain 1 write permission. It does not change the M-core's
domain assignment, configure GPIO1's policy, or lock a SEMA42 gate.

**This command overwrites the whole register; it is not a read-modify-write.**
If the initial value differs, preserve the platform's intended permissions
instead of blindly writing `0x0f`. In particular, a full overwrite can remove
Domain 2/3 permissions or change the SREQ bit (bit 30). Writing zero to LCK
(bit 31) cannot unlock an already locked configuration.

This is test-only authorization to modify RDC, not a production isolation
policy. It does not write eMMC or save the U-Boot environment. Reset before
repeating the test or booting Linux so boot firmware reestablishes its policy.

Starting the TCM image from U-Boot using eMMC
===========================================
1. Build the TCM image from the SDK source directory:
   ```
   west build -p always examples/driver_examples/rdc --toolchain armgcc --config release -b evkmimx8mn
   ```
   The image is `rdc_cm7.bin`; it runs from TCM, not from DDR. IAR `release`
   is also supported.
2. Connect the board's USB data/download port to the host in addition to the
   serial cable. Open both A-core and M-core UARTs at 115200 baud and interrupt
   U-Boot autoboot on the A-core UART. Check the existing storage configuration:
   ```
   mmc list
   mmc dev
   printenv mmcdev mmcpart loadaddr
   mmc part
   ```
   Representative output from the tested board:
   ```text
   u-boot=> mmc list
   FSL_SDHC: 1
   FSL_SDHC: 2 (eMMC)
   u-boot=> mmc dev
   switch to partitions #0, OK
   mmc2(part 0) is current device
   u-boot=> printenv mmcdev mmcpart loadaddr
   mmcdev=2
   mmcpart=1
   loadaddr=0x40400000
   ```
   Confirm the eMMC device and its FAT boot partition before using `2:1`
   below. For this configuration, expose eMMC with:
   ```
   ums 0 mmc 2
   ```
3. On the host, identify the newly enumerated UMS disk and mount its FAT boot
   partition with the required host permissions. Copy `rdc_cm7.bin` into that
   partition, verify the copied image, sync, and unmount it. Do not format the
   disk or overwrite existing boot files. Then press Ctrl+C in U-Boot to leave
   UMS. If USB initialization fails, check the USB data cable/port; the UART
   connection alone is not sufficient. If host mounting needs administrator
   authorization, obtain it before copying. Do not interrupt UMS while the
   filesystem is mounted.
4. Check RDC's own peripheral access policy before starting the M-core:
   ```
   md.l 303d0474 1
   ```
   Only for the `0x0000000b` policy described above, grant Domain 1 write
   access and verify the readback:
   ```
   mw.l 303d0474 0000000f
   md.l 303d0474 1
   ```
   Expected readback is `0000000f`. Stop and check the boot firmware allocation
   if the value differs or the configuration is locked.
5. Load the image into a DDR staging buffer, copy it into the A-core alias of
   M-core TCM, and start it. Recent U-Boot versions reserve TCM and reject a
   direct `fatload` into that region:
   ```
   fatload mmc 2:1 40400000 rdc_cm7.bin
   cp.b 40400000 7e0000 ${filesize}
   dcache flush
   bootaux 7e0000
   ```
   Verify `fatload` succeeds before executing `cp.b` or `bootaux`. The image
   still executes from TCM, not from the DDR staging buffer. Capture M-core UART
   at 115200 baud. Reset the board before repeating the test or booting Linux
   so boot firmware restores its resource policies.

U-Boot configuration and M-core start log
========================================
The following is the complete command/output record of the final startup
after a reset, excluding the preceding SPL/U-Boot banner. It uses the validation
image named `rdc93029.bin`, not the default output filename. The image size,
CRC, and entry address vary with the build; compare CRC against your own image.

```text
u-boot=> mw.l 303d0474 f
u-boot=> md.l 303d0474 1
303d0474: 0000000f                             ....
u-boot=> mw.b 40400000 0 202c
u-boot=> fatload mmc 2:1 40400000 rdc93029.bin
8236 bytes read in 3 ms (2.6 MiB/s)
u-boot=> crc32 40400000 202c
crc32 for 40400000 ... 4040202b ==> 6f556ba4
u-boot=> cp.b 40400000 7e0000 202c
u-boot=> dcache flush
u-boot=> bootaux 7e0000
## No elf image at address 0x007e0000
## Starting auxiliary core stack = 0x20020000, pc = 0x000002CD...
u-boot=>
```

Clearing the staging buffer before loading demonstrates that the image is read
from eMMC rather than reused from RAM. It is optional; if used, take the byte
count from your build. `No elf image` is expected for a raw BIN: U-Boot reads
the stack and entry from its vector table and starts the core.

The eMMC validation image was transferred by serial S-record loading into DDR
followed by U-Boot `fatwrite`, because the host could not authorize a UMS mount.
The subsequent readback comparison, reset, eMMC reload, and startup were
verified. This is an alternative transfer method, not proof of a UMS host copy.
For that alternative, use the actual image size, a new filename, and a
non-overlapping readback buffer; verify every byte before starting the image.

Troubleshooting
===============
- If RDC write access is missing, the example stops before attempting RDC writes:
  ```text
  MCUX SDK version: <SDK version>

  RDC Example:
  RDC configuration requires write access for domains 1 and 1.
  Configure the boot firmware RDC permissions before starting this example.
  Example error
  ```
  This is a boot-firmware permission issue, not evidence of a SEMA42 lock failure.
- If `fatload` to `0x7e0000` reports `Reading file would overwrite reserved
  memory`, use the DDR staging and TCM copy procedure above.
- If a test still fails after granting RDC write access, inspect the allocation
  and locks of GPIO1, SEMA42 gate 0, and OCRAM, and capture both UART logs.
  Passing this boot-permission test does not establish the cause of a separate
  SEMA42 access-control failure.

Validation
==========
Both ARM GCC and IAR release builds and their positive/negative RDC permission
tests were run on EVK-MIMX8MN. The final ARM GCC image was also reloaded from
eMMC after reset, CRC checked, and run successfully. The tested boot firmware
was U-Boot `2026.04-lf_v2026.04+ga50be80f7ba+p0` with BL31
`v2.14.1(release):lf-6.18.20-2.0.0-rc1-1-g6cfb4d210`.

Running the demo
================
The log below is shown in the terminal window:
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
MCUX SDK version: <SDK version>

RDC Example:
RDC Peripheral access control
RDC Peripheral access control with SEMA42
RDC memory region access control

RDC Example Success
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
