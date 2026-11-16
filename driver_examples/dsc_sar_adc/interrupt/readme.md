# dsc_sar_adc_interrupt

## Overview

The dsc_sar_adc_interrupt example shows how to use interrupt with the DSC SARADC driver.

This chip integrates one SAR ADC with A-side conversion channels. Multi-channel conversion is performed through a scan sequence built from command buffers (CMD).

This example demonstrates the following features:

- Initializes the SARADC with the default configuration, enabling analog pre-enable to minimize trigger latency.
- Configures command buffers to form a scan sequence (all applied by `SARADC_Init`):
  - CMD1: A-side single-ended conversion, 12-bit standard resolution.
  - CMD2: marked as the sequence end command so the scan terminates after CMD1.
- Enables the End-of-Scan interrupt for ADCA via the config structure.
- Runs a full calibration (offset, optional high-speed, and gain calibration).
- On each key press, issues a software trigger (Trigger0) to start a conversion sequence. In the End-of-Scan interrupt, the conversion result is read and the flag cleared, then the 12-bit result (located at bit[14:3]) is right-shifted by 3 and printed over the serial console.


## Supported Boards

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
