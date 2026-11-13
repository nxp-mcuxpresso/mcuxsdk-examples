Hardware requirements
===================
- Mini/micro USB cable
- Network cable RJ45 standard
- EVKB-MIMXRT1060 board
- EtherCAT servo drives and motors matching the application's `servo[]` configuration
- Suitable power supplies for the servo drives
- Personal Computer

Board settings
============
No special settings are required.

Prepare the Demo
================
1.  Connect a USB cable between the host PC and the OpenSDA USB port on the target board.
2.  Secure the motors, connect the servo drives in the order specified by `servo[]`, and connect the first drive's EtherCAT input to the target board. Power the drives with the motor area clear.
3.  Open a serial terminal with the following settings:
    - 115200 baud rate
    - 8 data bits
    - No parity
    - One stop bit
    - No flow control
4.  Write the program to the flash of the target board.
5.  Press the reset button on your board to start the demo.

