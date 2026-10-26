Hardware requirements
=====================
- Type-C USB cable
- MIMXRT2660-EVK board
- Personal Computer

Board settings
==============
Remove resistors R780-R790, populate resistors R791-801.
Remove resistors R802-R811, populate resistors R812-821.
Disconnect R246 1-2, connect R246 - 1 to J73 - 23.

Connect the XSPI1 leader and SPI follower through J73 (silk "SRAMC")
as shown below. The default SDRx8 mode requires all data connections. For
SDRx4 mode, connect only DATA0 through DATA3, CLK, and CS.

~~~~~~~~~~~~~~~~~~~~~~  ~~~~~~~~~~~~~~~~~~~~~~
XSPI1 Leader            SPI_FLR Follower
J73     pin             J73     pin
DATA0   3               DATA0   16
DATA1   4               DATA1   17
DATA2   5               DATA2   18
DATA3   6               DATA3   19
DATA4   8               DATA4   22
DATA5   9               DATA5   24
DATA6   10              DATA6   21
DATA7   13              DATA7   26
CLK     7               CLK     15
DQS     14              DQS     20
CS      23              PIO7_6 (fly-wire to pin 23)
~~~~~~~~~~~~~~~~~~~~~~  ~~~~~~~~~~~~~~~~~~~~~~

Prepare the Demo
================
1. Connect the jumper wires as described in Board settings.
2. Connect a USB cable between the PC host and the MCU-Link USB port on the board.
3. Open a serial terminal with the following settings:
   - 115200 baud rate
   - 8 data bits
   - No parity
   - One stop bit
   - No flow control
4. Download the program to the target board.
5. Launch the debugger in your IDE to begin running the demo.

Running the demo
================
When the example runs successfully, the following message is displayed in the
terminal:

~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
SPI Follower single-board loopback
[Follower] Root Clock: 200MHz, IO Mode: SDRx8
[Follower] Initialized.
[Leader] Initialized.
[Leader] Wait for follower ready...
[Leader] Follower status: 0x3006
[Leader] Sending mailbox messages to the follower...
[Follower](interrupt) Mailbox data: Box[0] 0x0. ... Box[8] 0x8.
[Leader] Waiting for follower mailbox interrupt handling...
[Leader] Mailbox test passed.
[Leader] Writing follower memory: ...
[Leader] Read back: ...

PASS - SPI leader read/wrote the SPI follower memory.
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
