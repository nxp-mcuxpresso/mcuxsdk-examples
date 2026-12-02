Hardware requirements
=====================
- Micro USB cable
- EVK-MIMX8M Plus board
- J-Link Debug Probe (standalone debugger flow only)
- 12V power supply
- Personal Computer

Board settings
============
No special settings are required.

Flash and DDR targets are not supported. Boot firmware may assign the resources
used by this example to the A-core. Before starting a TCM image from U-Boot,
ensure the M-core's domain has write access to RDC itself and exclusive access
to GPIO1, SEMA42 gate 0, and the tested OCRAM region. Do not run Linux
concurrently.

Prepare the Demo
===============
1.  Connect 12V power supply and J-Link Debug Probe to the board, switch SW3 to power on the board
2.  Connect a USB cable between the host PC and the J23 USB port on the target board.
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
The M-core uses Domain 1 and needs write access to RDC configuration registers
to set up the peripheral and memory tests and recover from their intentional
access faults. RDC itself is peripheral 29, so its PDAP address is:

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

Inspect the actual boot firmware policy on this board. If it is `0x0000000b`,
Domain 1 has read access but cannot configure RDC. For this specific initial
value, `mw.l 303d0474 f` writes one 32-bit value, `0x0000000f`, granting Domain 1
write access while retaining Domain 0 read/write access. It does not change
the M-core's domain assignment, GPIO1 policy, or SEMA42 gate ownership.

**This is a whole-register overwrite, not a read-modify-write.** Do not use
`0x0f` blindly for a different initial policy: it can remove Domain 2/3
permissions or change SREQ (bit 30). Writing zero to LCK (bit 31) does not
unlock a locked configuration. Obtain the required allocation from the boot
firmware if the policy differs or the resources are locked.

Granting access to configure RDC is test-only authorization, not a production
isolation policy. The command does not write eMMC or save the U-Boot environment.
Reset before repeating the test or booting Linux to reestablish boot policy.

Starting the TCM image from U-Boot using eMMC
===========================================
The following procedure is based on the i.MX8MP register and TCM address
definitions. It has not been hardware-validated on EVK-MIMX8MP; verify the
storage device, available DDR staging address, and firmware policy on your board.

1. Build from the SDK source directory, explicitly selecting the M-core:
   ```
   west build -p always examples/driver_examples/rdc --toolchain armgcc --config release -b evkmimx8mp -Dcore_id=cm7
   ```
   The image is `rdc_cm7.bin` and runs from TCM. IAR `release` is also supported.
2. Connect the USB data/download port to the host in addition to the UART cable.
   Open A-core and M-core UARTs at 115200 baud and interrupt U-Boot autoboot.
   Inspect the existing configuration; no `setenv` or `saveenv` is required:
   ```
   mmc list
   mmc dev
   printenv mmcdev mmcpart loadaddr
   mmc part
   ```
   Identify the eMMC device and FAT boot partition. The commands below assume
   eMMC device 2, boot partition 1, and an available staging buffer at
   `0x40400000`; replace them if the actual board configuration differs.
3. Expose the identified eMMC device through UMS:
   ```
   ums 0 mmc 2
   ```
   On the host, identify and mount the newly enumerated FAT boot partition with
   authorized permissions. Copy `rdc_cm7.bin`, verify it against the source
   image, sync, and unmount before pressing Ctrl+C in U-Boot to leave UMS.
   Do not format the disk or replace existing boot files. A UART cable alone
   does not provide USB mass-storage access. If host mounting needs administrator
   authorization, obtain it rather than interrupting an active mount.
4. Read the RDC policy:
   ```
   md.l 303d0474 1
   ```
   Only if it is the `0x0000000b` policy described above, grant Domain 1 write
   access and check that the readback is `0000000f`:
   ```
   mw.l 303d0474 f
   md.l 303d0474 1
   ```
   Stop if the write does not take effect.
5. Load into DDR, then copy to the A-core alias of M-core ITCM and start:
   ```
   fatload mmc 2:1 40400000 rdc_cm7.bin
   cp.b 40400000 7e0000 ${filesize}
   dcache flush
   bootaux 7e0000
   ```
   Verify `fatload` succeeds before executing `cp.b` or `bootaux`. The
   i.MX8MP M-core ITCM system alias is `0x007e0000`; the image still runs from
   TCM, not from the staging buffer. Some U-Boot versions reserve TCM and
   reject direct filesystem loading into it, hence the DDR staging step.

U-Boot configuration and M-core start log
========================================
This is an **illustrative expected transcript**, not an EVK-MIMX8MP hardware
capture. The initial policy must be checked, and size, stack, and entry depend
on the image. Capture both UARTs when validating on this board.

```text
u-boot=> md.l 303d0474 1
303d0474: 0000000b
u-boot=> mw.l 303d0474 f
u-boot=> md.l 303d0474 1
303d0474: 0000000f
u-boot=> fatload mmc 2:1 40400000 rdc_cm7.bin
<image size> bytes read
u-boot=> cp.b 40400000 7e0000 ${filesize}
u-boot=> dcache flush
u-boot=> bootaux 7e0000
## No elf image at address 0x007e0000
## Starting auxiliary core stack = <stack address>, pc = <entry address>...
u-boot=>
```

`No elf image` is expected for a raw BIN: U-Boot reads the stack and entry from
its vector table. Confirm successful M-core output rather than treating this
message alone as a startup failure.

Troubleshooting
===============
- The example checks RDC write access before configuring RDC. Missing permission
  produces the following error for Domain 1:
  ```text
  MCUX SDK version: <SDK version>

  RDC Example:
  RDC configuration requires write access for domains 1 and 1.
  Configure the boot firmware RDC permissions before starting this example.
  Example error
  ```
  Adjust the boot firmware allocation; this error does not demonstrate a
  SEMA42 lock failure.
- If filesystem loading into TCM reports `Reading file would overwrite reserved
  memory`, use the DDR staging and TCM copy procedure above.
- If a test still fails after granting RDC write access, inspect allocation
  and locks of GPIO1, SEMA42 gate 0, and OCRAM, and ensure Linux is not running.
  Do not assume all SEMA42 failures have the same cause as missing RDC write access.

Validation
==========
EVK-MIMX8MP ARM GCC and IAR release builds were checked; hardware execution was
not verified. For measured startup, permission, and eMMC readback logs on the
other affected platform, see the
[EVK-MIMX8MN RDC README](../../../evkmimx8mn/driver_examples/rdc/example_board_readme.md).
The observed i.MX8MN BL31 policy must not be assumed to apply to every i.MX8MP
boot firmware.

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
