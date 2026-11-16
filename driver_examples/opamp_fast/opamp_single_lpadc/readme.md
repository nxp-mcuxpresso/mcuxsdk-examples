# opamp_fast_lpadc

## Overview

The OPAMP single lpadc example demonstrates how to use the OPAMP driver.
LPADC measures the circuit input and OPAMP output, and the terminal prints
the measured voltages and a calculated theoretical output. Follow the
board-specific settings linked below for connections.

## Circuit

```text
                               Vref
                                 |
                               [R3]                   |\
                                 |           Inp      | \
GND      --------[R1]------------+--------------------|+ \
                               [R3]                   |   \
                                 |                    |    >----------+---- Vout
                                GND                   |   /           |
Ui       --------[R1]-----------------------+---------|- /            |
                                            | Inn     | /             |
                                            |         |/              |
                                            +---------[R2]------------+
```

The two `R1` resistors are equal, as are the two `R3` resistors.
`Vref` is the external reference voltage applied to the upper `R3`, not `Inp`.
`Inp` and `Inn` are the OPAMP pin voltages. LPADC measures the external input
`Ui` before `R1` and the output `Vout`, not `Inn`.

## Relationships and derivation

For an ideal OPAMP in linear negative feedback, input current is zero and
`Inp = Inn`. Kirchhoff's current law gives:

```text
(Vref - Inp) / R3 = Inp / R3 + Inp / R1

(Ui - Inn) / R1 = (Inn - Vout) / R2
```

Rearranging each equation:

```text
Vref * R1 = Inp * (2 * R1 + R3)
Inp = Vref * R1 / (2 * R1 + R3)

Ui * R2 + Vout * R1 = Inn * (R1 + R2)
Vout = Inn * (R1 + R2) / R1 - Ui * R2 / R1
```

Substituting `Inn = Inp` gives the theoretical output:

```text
Vout = Vref * (R1 + R2) / (2 * R1 + R3) - Ui * R2 / R1
```

Both `R3` resistors contribute to the INP voltage, giving the denominator
`2 * R1 + R3`.

## Supported Boards
- [FRDM-MCXA174](../../../_boards/frdmmcxa174/driver_examples/opamp/opamp_lpadc/example_board_readme.md)
- [FRDM-MCXA344](../../../_boards/frdmmcxa344/driver_examples/opamp/opamp_lpadc/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
