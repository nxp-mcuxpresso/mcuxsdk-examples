This file contains the general information which can be shared by the examples on this board.
The example specific information can be found in *readme.md* or *example_board_readme.md*.

General Example Settings
========================
Hardware requirements
---------------------
- Type-C USB cable
- FRDM-IMXRT1152 board
- Personal Computer

Board revision note (Gigabit Ethernet / ENET_1G)
------------------------------------------------
The SDK defaults to the Rev.B board, where the 1G PHY (YT8531, PHY1) is at MDIO address 0x05.
On Rev.A boards the PHY1 address is 0x01. If the example prints "Cannot initialize PHY" on a
Rev.A board, change `BOARD_ENET1_PHY_ADDRESS` in `board.h` from `(0x05U)` to `(0x01U)` and rebuild.

Prepare the Demo
---------------
1.  Connect a USB cable between the host PC and the OpenSDA USB port on the target board.
2.  Open a serial terminal with the following settings:
    - 115200 baud rate
    - 8 data bits
    - No parity
    - One stop bit
    - No flow control
3.  Download the program to the target board.
4.  Either press the reset button on your board or launch the debugger in your IDE to begin running the demo.
