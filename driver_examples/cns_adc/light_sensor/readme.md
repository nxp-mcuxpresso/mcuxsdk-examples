# cns_adc_light_sensor

## Overview
The adc_light_sensor example shows how to use the ADC driver to measure the voltage value
in the circuit with a light sensor

In this example, ADC resolution is set as 16bit, the reference voltage is selected as the internal 1.2V bandgap, and input
gain is set as 1. So the input voltage range is from 0 to 1.2V. Users can trigger ADC conversion by pressing any key in the
terminal. ADC interrupt will be asserted once the conversion is completed.

The conversion result can be calculated via the following formula:
    Conversion Result = (Vin / Vref) * 32767

## Supported Boards
- [FRDM-RW610FML](../../../_boards/frdmrw610fml/driver_examples/adc/light_sensor/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
