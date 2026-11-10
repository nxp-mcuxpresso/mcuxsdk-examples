Hardware requirements
=====================
- Type-C USB cable
- MCXW70-LOC Board
- Personal Computer

Board settings
==============
Connect PTC7 (J14-5) to PTC6 (J14-4) using a jumper wire.
PTC7 is configured as the PWM output pin and
PTC6 is connected to the LED,
allowing the LED to be driven by the PWM signal.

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
The log below shows the output of the demo in the terminal window:
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
TPM example for output compare

You will see the output signal toggle
Probe the signal using an oscilloscope
TPM example to output PWM on 2 channels

If an LED is connected to the TPM pin, you will see a change in LED brightness if you enter different values
If no LED is connected to the TPM pin, then probe the signal using an oscilloscope
Please enter a value to update the Duty cycle:
Note: The range of value is 0 to 9.
For example: If enter '5', the duty cycle will be set to 50 percent.
Value:
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Please monitor the PWM waveform on connector J9, pin 3 (PTB0) using an oscilloscope.
Additionally, observe the yellow LED for visual confirmation of the PWM signal.
