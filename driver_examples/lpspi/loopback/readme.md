# lpspi_loopback

## Overview

The lpspi_loopback demo shows how the lpspi do a loopback transfer, LPSPI
master will transmit data to itself, so please connect the SOUT pin to SIN
pin directly.

## Running the demo

When the example runs successfully, you can see the similar information from the terminal as below.

LPSPI functional interrupt example start.
This example use one lpspi instance as master and another as slave on one board.
Master uses interrupt way and slave uses interrupt way.
Note that some LPSPI instances interrupt is in INTMUX ,you should set the intmux when you porting this example accordingly
Please make sure you make the correct line connection. Basically, the connection is:
LPSPI
   SOUT     --    SIN

LPSPI loopback example start
LPSPI loopback test pass!!!

## Supported Boards
- [FRDM-MCXC353](../../../_boards/frdmmcxc353/driver_examples/lpspi/loopback/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
