Hardware requirements
=====================
- Type-C USB cable
- MCXW70-LOC Board
- Personal Computer
- Oscilloscope

Board settings
==============
* Probe the pwm signal using an oscilloscope
 - PWM0_A0 output signal J10-3 (PTA16).
 - PWM0_A1 output signal J10-1 (PTA18).
 - PWM0_A2 output signal J13-2 (PTA20).
 - PWM0_B0 output signal J10-4 (PIA17).
* Connect the following pins to GND for normal PWM operation:
 - TRGMUX_IN1 input signal J9-1  (PTA0).
 - TRGMUX_IN2 input signal J14-1 (PTD3).
* Connet J9-7(V_BRD) to following pins to set PWM output in fault state
 - TRGMUX_IN1 input signal J9-1  (PTA0).
 - TRGMUX_IN2 input signal J14-1 (PTD3).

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
FlexPWM driver example
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

