Hardware requirements
=====================
- Type-C USB cable
- MIMXRT2660-EVK board
- Personal Computer

Board settings
============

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
================
This example using TAMPER0 pin as passive tamper and TAMPER pin 1 and 0 as active tamper pair.
Pin 0 is set as active tamper rx and Pin 1 as active tamper tx. Pin 0 is shared by the passive and the active tamper example.

| TAMPER pin | Function            | PIN NAME | Tamper header|
|------------|---------------------|----------|--------------|
| 0          | Passive / Active RX | PIO0_2   | J51-2        |
| 1          | Active TX           | PIO0_3   | J51-3        |

Without connecting tamper pin it should trigger tamper event and output log should look like log below

When Tamper 0 (J51-2) is connected to VDD_1V8_AON (J51-1), In output log line Tampering detected on Passive TAMPER should change to No tampering detected on Passive TAMPER

When Tamper 0 and 1 is connected together (J51-2 to J51-3), In output log line Tampering detected on active tamper should change to No tampering detected on active tamper

The log below shows the output of the tdet driver demo in the terminal window:
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
TDET Peripheral Driver Example

Tampering detected Tamper Detect Flag is set

Passive tamper example
Tampering detected on Passive TAMPER

Active tamper example
Tampering detected on active tamper

End of example
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
