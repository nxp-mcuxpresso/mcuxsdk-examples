# cadc_expansion_mux_aux_opamp_err051396

## Overview

The CADC expansion mux aux OPAMP errata err051396 application demonstrates when ADC mux aux circle may stop 
by failure, and how to apply the workaround to fix it. This application is based on CADC expansion mux aux OPAMP 
application, please refer to it for additional information.
The difference is that the OPAMPA/B output is connected to ADCA/B within chip without board external wire 
connections. The ADC mux aux scan mode is changed to scan mode 2: The sample completion of either ANA4/ANB4 or 
ADCA/ADCB on-chip analog signal enables subsequent selected channel.

In this application, the scan sequence is defined as:
[A7 A0 A0 B7 A0 A0 B7 A0 A0 A7 A0 A0 B7 A0 A0 A7]
After 3 rounds of scan, the ADC mux aux circle for ADCB stops, and will not continue. This makes the measurement 
on ADCB (value1 in promped message) not change again.
By applying workaround, the above error is fixed, and ADC mux aux circle for ADCB continues normally.
For more details on err051396, please check errata document.

## Supported Boards
- [MC56F80000-EVK](../../../_boards/mc56f80000evk/driver_examples/cadc/expansion_mux_aux_opamp_err051396/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
