# flexspi_flr_ocram_polling_transfer

## Overview
The flexspi_flr_ocram_polling_transfer example shows how to use the spi leader to access the OCRAM via the spi follower:

In this example, FlexSPI and FlexSPI Follower are both enabled. The FlexSPI will read and write the internal OCRAM
controlled by FlexSPI Follower. During this process, FlexSPI will send a mailbox to the FlexSPI follower to trigger
an interrupt.

## Supported Boards
- FRDM-IMXRT1186

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
