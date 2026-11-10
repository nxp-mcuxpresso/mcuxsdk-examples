Hardware requirements
=====================
- Type-C USB cable
- MCXW70-LOC Board
- Personal Computer

Board settings
==============
This example project uses LPCMP0 to compare the voltage signal input from channel 1(PTA19)
with the voltage signal(half of VREFH = 1.5V) output by LPCMP's internal DAC.
The voltage signal input from PTA19 corresponding JP18-3 should
be used to observe the dynamical IO state. You will see the yellow led toggle with the voltage change.

Prepare the Demo
================
1. Connect a USB cable between the host PC and the LOC board J7.
2. Open a serial terminal on PC for the serial device with these settings:
    - 115200 baud rate
    - 8 data bits
    - No parity
    - One stop bit
    - No flow control
3. Download the program to the target board.
4. Either press the reset button on your board or launch the debugger in your IDE to begin running
   the demo.

Running the demo
================
The following lines are printed to the serial terminal when the demo program is executed.
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
LPCMP Interrupt Example.
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

