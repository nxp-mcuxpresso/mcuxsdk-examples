# opamp_fast_lpadc

## Overview

The OPAMP lpadc example demonstrates how to use the OPAMP driver.
OPAMP0 buffers the reference voltage (Vref), which feeds the OPAMP1
non-inverting branch through an external resistor. Connect the circuit
positive input to a voltage source and an LPADC channel, and the circuit
negative input to GND. LPADC also measures the OPAMP0 and OPAMP1 outputs.

The circuit positive and negative inputs feed OPAMP1 INP and INN through
their respective input resistors. LPADC samples the circuit positive-input
voltage at the external terminal.

When this example runs successfully, the terminal will print the
OPAMP0 output port voltage value, the circuit positive-input
voltage value, the OPAMP1 output voltage value measured using
lpadc, and the theoretical OPAMP1 output value.

The theoretical calculated value should be very close to the value
measured by LPADC.

OPAMP1 input and output relationship formula: Vout = Vref + (R2 / R1 * (Vp - Vn)).

Here, Vref is the OPAMP0 output voltage; Vp and Vn are the external circuit
positive- and negative-input voltages, respectively.

## Supported Boards
- [FRDM-MCXA346](../../../_boards/frdmmcxa346/driver_examples/opamp/opamp_lpadc/example_board_readme.md)
- [FRDM-MCXA366](../../../_boards/frdmmcxa366/driver_examples/opamp/opamp_lpadc/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
