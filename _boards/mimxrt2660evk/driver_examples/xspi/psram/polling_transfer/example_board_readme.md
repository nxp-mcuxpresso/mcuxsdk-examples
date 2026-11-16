Hardware requirements
=====================
- USB Type-C cable
- MIMXRT2660-EVK RevB board (on-board W958D6 HyperBus PSRAM on XSPI1)
- Personal Computer

Board settings
==============
No special settings are required.

Prepare the Demo
================
1. Connect the USB cable between the PC host and the MCU-Link USB port on the board.
2. Open a serial terminal with the following settings:
   - 115200 baud rate
   - 8 data bits
   - No parity
   - One stop bit
   - No flow control
3. Download the program to the target board.
4. Launch the debugger in your IDE to begin running the demo.

Running the demo
================
When the example runs successfully, the following message is displayed in the terminal:

~~~~~~~~~~~~~~~~~~~~~
XSPI example started!
AHB Command Read/Write data successfully at all address range !
IP Command Read/Write data successfully at all address range !
~~~~~~~~~~~~~~~~~~~~~

Note
====
- The board-specific ops configure the W958D6 for variable latency and program
  the RT2660 XSPI access descriptors.
- AHB accesses use the LLC window; IP commands use the direct window and
  maintain L1 and LLC coherence.
- PSRAM-resident targets use a 32 KB test window carved out by the
  example-private linker scripts, with reconfiguration code in ITCM/DTCM.
- The APS PSRAM example for RevA is available in examples_int.
