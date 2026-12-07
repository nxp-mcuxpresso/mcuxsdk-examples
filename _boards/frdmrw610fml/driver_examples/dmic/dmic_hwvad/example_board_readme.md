Hardware requirements
=====================
- USB Type-C cable
- FRDM-RW610FML board
- Personal Computer

Board settings
==============
No special settings are required.

Usage Note:
- Gently remove tape before use
- Do not touch the port hole
- Avoid liquid contact near the microphones

Prepare the Demo
================
1.  Connect a USB Type-C cable between the PC host and the MCU-Link USB port (J15) on the board
2.  Open a serial terminal with the following settings:
    - 115200 baud rate
    - 8 data bits
    - No parity
    - One stop bit
    - No flow control
3.  Download the program to the target board.
4.  Launch the debugger in your IDE to begin running the demo.

Running the demo
================
1.  Launch the debugger in your IDE to begin running the demo.
The following lines are printed to the serial terminal when the demo program is executed.
~~~~~~~~~~~~~~~~~~~~~~~~~~~
Configure DMIC
~~~~~~~~~~~~~~~~~~~~~~~~~~~
2. This example wakes up microcontroller on any voice activity.
   Speak on DMIC, you can see serial message "Going into sleep" and "Just woke up" will be transmitted.
