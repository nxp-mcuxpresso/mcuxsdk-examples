Hardware requirements
=====================
- USB Type-C cable
- FRDM-IMX93W board
- J-Link Debug Probe
- 12V~20V power supply
- Personal Computer

Board settings
============
- Connect ADC channel0 (ADC_CH_00) to voltage supply which is 1.8v.
- Connect ADC channel1 (ADC_CH_01) to voltage supply which is 1.65v.
- ADC channel2 (ADC_CH_02) is forced pulled down with resistance. Please ignore its test result.

#### Please note this application can't support running with Linux BSP! ####

Prepare the Demo
===============
1.  Connect 12V~20V power supply and J-Link Debug Probe to the board, switch SW301 to power on the board.
2.  Connect a USB Type-C cable between the host PC and the J1401 USB port on the target board.
3.  Open a serial terminal with the following settings:
    - 115200 baud rate
    - 8 data bits
    - No parity
    - One stop bit
    - No flow control
4.  Download the program to the target board.
5.  Either re-power up your board or launch the debugger in your IDE to begin running the example.

Running the demo
================
When the example runs successfully, you will see similar information from the terminal shown below.

~~~~~~~~~~~~~~~~~~~~~
 ADC selftest example.
 The channel 0 ADC conversion data is 4079.
 The channel 1 ADC conversion data is 3743.
 The channel 2 ADC conversion data is 2048.
 The channel 0 ADC conversion data is 4092.
 The channel 1 ADC conversion data is 3742.
 The channel 2 ADC conversion data is 2050.
 The channel 0 ADC conversion data is 4092.
 The channel 1 ADC conversion data is 3744.
 The channel 2 ADC conversion data is 2051.
 The channel 0 ADC conversion data is 4093.
 The channel 1 ADC conversion data is 3741.
 The channel 2 ADC conversion data is 2051.
 The channel 0 ADC conversion data is 4091.
 The channel 1 ADC conversion data is 3744.
 The channel 2 ADC conversion data is 2049.
 Self-test error occurred!
 ADC self-test watchdog sequence error occurred.
~~~~~~~~~~~~~~~~~~~~~
