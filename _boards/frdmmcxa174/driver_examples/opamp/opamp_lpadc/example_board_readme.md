Hardware requirements
=====================
- Type-C USB cable
- FRDM-MCXA174 board
- Personal Computer

Board settings
==============
This example uses OPAMP0.
- Connect the circuit positive input (SJ2-3) to GND.
- Connect the circuit negative input (SJ3-3) to a voltage source.
- Connect the same circuit negative input (SJ3-3) to J2-9 (ADC0_A1).

These are circuit inputs before the input resistors, not the OPAMP INP/INN pins.

Prepare the Demo
===============
1.  Connect a micro USB cable between the PC host and the MCU-Link USB port on the board
2.  Open a serial terminal with the following settings (See Appendix A in Getting started guide for the description of how to determine serial port number):
    - 115200 baud rate
    - 8 data bits
    - No parity
    - One-stop bit
    - No flow control
3.  Download the program to the target board.
4.  Either press the reset button on your board or launch the debugger in your IDE to begin running the demo.

Running the demo
===============
The terminal prints the following fields; values depend on the input and reference voltages:

```text
 Opamp lpadc example.
 Please press any key to get opamp output value.
 Opamp output voltage = <measured output> mv
 Circuit negative input voltage = <measured circuit input> mv
 Opamp theoretical output value = <calculated output> mv
```

The theoretical output is:

```text
Vout = Vref * (R1 + R2) / (2 * R1 + R3) - Ui * R2 / R1
```

`Ui` is the circuit negative-input voltage, not the INN pin voltage.
`Vref` is the external reference voltage applied to the upper divider resistor.

Supply variation, resistor tolerances, OPAMP offset, and LPADC measurement error
can cause differences between measured and theoretical output voltages.
Keep the OPAMP output in its linear range and the circuit input within the LPADC pin's allowed voltage range.
