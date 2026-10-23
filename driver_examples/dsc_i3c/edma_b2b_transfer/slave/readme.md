# i3c_edma_b2b_transfer_slave

## Overview
The example shows how to use the DSC I3C driver as slave to do board to board transfer with EDMA3.

In this example, one I3C instance acts as slave and another I3C instance on the other board acts as master.
The master performs dynamic address assignment (DAA) then sends data to the slave using I3C SDR mode.

## Running the demo
The following message shows in the terminal if the example runs successfully.

~~~
I3C board2board EDMA3 example -- Slave transfer.

Check I3C master I3C SDR transfer.
Slave received data :
0x 0  0x 1  0x 2  0x 3  0x 4  0x 5  0x 6  0x 7
0x 8  0x 9  0x a  0x b  0x c  0x d  0x e  0x f
0x10  0x11  0x12  0x13  0x14  0x15  0x16  0x17
0x18  0x19  0x1a  0x1b  0x1c  0x1d  0x1e  0x1f

I3C slave EDMA transfer completed.
~~~

## Supported Boards
- [MC56F85000-EVK](../../../_boards/mc56f85000evk/driver_examples/i3c/edma_b2b_transfer/slave/example_board_readme.md)
