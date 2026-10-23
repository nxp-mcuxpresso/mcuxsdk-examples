# i3c_edma_b2b_transfer_master

## Overview
The example shows how to use the DSC I3C driver as master to do board to board transfer with EDMA3.

In this example, one I3C instance acts as master and another I3C instance on the other board acts as slave.
The master first performs dynamic address assignment (DAA) to assign an address to the connected slave,
then uses I3C SDR mode to send data to the slave.

## Running the demo
The following message shows in the terminal if the example runs successfully.

~~~
I3C board2board EDMA3 example -- Master transfer.
Master will send data :
0x 0  0x 1  0x 2  0x 3  0x 4  0x 5  0x 6  0x 7
0x 8  0x 9  0x a  0x b  0x c  0x d  0x e  0x f
0x10  0x11  0x12  0x13  0x14  0x15  0x16  0x17
0x18  0x19  0x1a  0x1b  0x1c  0x1d  0x1e  0x1f

I3C master do dynamic address assignment to the I3C slaves on bus.

I3C master send data to slave.

I3C master EDMA transfer succeed.
~~~

## Supported Boards
- [MC56F85000-EVK](../../../_boards/mc56f85000evk/driver_examples/i3c/edma_b2b_transfer/master/example_board_readme.md)
