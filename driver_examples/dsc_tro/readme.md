# dsc_tro_interrupt

## Overview
The dsc_tro_interrupt is a demonstration program of the SDK DSC_TRO driver's features.

The TRO (Tracking Ring Oscillator) is an on-die PVT sensor. Its frequency is set by the
propagation delay of logic cells and varies with process, voltage and temperature. The peripheral
counts tro_clk cycles over a window of reference clock cycles and flags windows whose count falls
outside a pair of guard band thresholds. A phase comparator integrates the frequency error over
many windows for finer resolution.

The example does four things:

1. Enables the TRO with the default configuration and prints `VER_ID`.
2. Enables window mode with only the above WIN_MAX and below WIN_MIN interrupts. The thresholds
   are deliberately inverted, so every window trips both. The example prints the threshold flags
   taken in the interrupt, then stops window mode.
3. Restores the default thresholds, enables only the window expired interrupt, and converts the
   first snapshot to Hz.
4. Rounds the snapshot to the nearest tro_clk to reference clock ratio, programs it into the phase
   comparator, and integrates the phase counter over 1000 windows. The result is
   f_tro - ratio x f_ref in Hz. With a 24 MHz reference and a 2400-cycle window, the resolution
   is 10 Hz, against 10 kHz from a single window. If the counter saturates, the example reports
   it instead.

## Supported Boards

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
