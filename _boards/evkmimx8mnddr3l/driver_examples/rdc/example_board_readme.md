Hardware requirements
=====================
- Micro USB cable
- MIMX8MN6-EVK  board
- J-Link Debug Probe
- 12V power supply
- Personal Computer

Board settings
============
No special settings are required.

Flash and DDR executable targets are not supported. The TCM image can be started
from U-Boot after granting the M-core permission to configure RDC.
Do not run Linux or another application using GPIO1, SEMA42 gate 0, or the tested
OCRAM region concurrently.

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

Starting from U-Boot using eMMC
==============================
1. Build the TCM image from the SDK source directory:
   ```
   west build -p always examples/driver_examples/rdc --toolchain armgcc --config release -b evkmimx8mnddr3l
   ```
2. Open the A-core and M-core UARTs at 115200 baud and interrupt U-Boot autoboot.
   Confirm the eMMC device and FAT boot partition with `mmc list` and `mmc part`.
   The commands below assume eMMC device 2, partition 1.
3. Connect the USB data/download port to the host and run:
   ```
   ums 0 mmc 2
   ```
   Mount the exposed FAT partition with the required host permissions, copy
   `rdc_cm7.bin`, verify the copy, sync, and unmount before leaving UMS with
   Ctrl+C. Do not format the disk or overwrite existing boot files.
4. Check RDC's own access policy:
   ```
   md.l 303d0474 1
   ```
   Only if the initial value is `0000000b`, grant Domain 1 write permission:
   ```
   mw.l 303d0474 f
   md.l 303d0474 1
   ```
   Expected readback is `0000000f`. The address is RDC PDAP[29]:
   `0x303d0000 + 0x400 + 29 * 4`. The change adds Domain 1 write access
   (bit 2); Domain 0 retains read/write access.
   **`mw.l` overwrites the whole 32-bit register.** Do not blindly use it for a
   different initial policy or a locked configuration. This is test-only
   authorization, not a production isolation policy.
5. Load into DDR, then copy to TCM and start the M-core:
   ```
   fatload mmc 2:1 40400000 rdc_cm7.bin
   cp.b 40400000 7e0000 ${filesize}
   dcache flush
   bootaux 7e0000
   ```
   Continue only after `fatload` succeeds and the permission readback matches.
   DDR is only a staging buffer; execution remains in TCM. Direct `fatload`
   into `7e0000` may fail with `Reading file would overwrite reserved memory`.
   For a raw BIN, `No elf image` from `bootaux` is normal.
   Reset before repeating the test or booting Linux to restore boot policies.

This board reuses the evkmimx8mn RDC application configuration. See the
[evkmimx8mn instructions](../../../evkmimx8mn/driver_examples/rdc/example_board_readme.md)
for detailed register decoding and measured startup logs. The DDR3L variant
has not been hardware-verified in this investigation.

Running the demo
================
The log below is shown in the terminal window:
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
RDC Example:
RDC Peripheral access control
RDC Peripheral access control with SEMA42
RDC memory region access control

RDC Example Success
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
