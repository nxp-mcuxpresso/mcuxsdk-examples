Hardware requirements
=====================
- Type-C USB cable
- FRDM-MCXA287 board
- Personal Computer

Board settings
============
No special settings are required.

Prepare the Demo
===============
1.  Connect a USB Type-C cable between the host PC and the MCU-Link USB port on the target board.
2.  Open a serial terminal with the following settings:
    - 115200 baud rate
    - 8 data bits
    - No parity
    - One stop bit
    - No flow control
3.  Download the program to the target board.
4.  Either press the reset button on your board or launch the debugger in your IDE to begin running the demo.

Running the demo
===============
When the example runs successfully, you can see the similar information from the terminal as below.
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

SGI PKC SPAKE2+ example

============================
Matter (MATTER_PAKE) SPAKE2+ example:pass
draft-02 SPAKE2+ key schedule example:pass
CCC Digital Key SPAKE2+ example:pass
RFC9383 SPAKE2+ example:pass
KeySchedule helper unit test:pass

============================
RESULT: All 5 test PASS!!
SGI PKC example END
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
