Hardware requirements
=====================
- Type-C USB cable
- MIMXRT2660-EVK board
- Personal Computer

Note
====
The example is set up for the XSPI NOR (xspi_nor) targets only.

Board settings
==============
No special settings are required.

Prepare the Demo
================
1.  Connect a USB cable between the host PC and the debug USB port on the target board.
2.  Open a serial terminal with the following settings:
    - 115200 baud rate
    - 8 data bits
    - No parity
    - One stop bit
    - No flow control
3.  Download the secure and the non-secure program to the target board.
4.  Either press the reset button on your board or launch the debugger in your IDE to begin running the demo.

Running the demo
================
The log below shows the output of the hello world demo in the terminal window:
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
Hello from secure world!
Entering normal world.
Welcome in normal world!
This is a text printed from normal world!
Comparing two strings in secure world
String 1: Test1
String 2: Test2
Both strings are not equal!
Testing NS callback with scalar argument...
Input string: 'Hello TrustZone!'
String length calculated in Secure world: 16
NS callback received scalar result from Secure world: 16
GetStringLength_NSE return value: 16
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
