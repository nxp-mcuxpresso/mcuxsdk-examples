Hardware requirements
=====================
- Type-C USB cable
- IMXRTL345MB board
- Personal Computer

Board settings
============
No special settings are required.

Memory split
============
The secure and the non-secure application each get half of the TCMs:

| Memory | Secure                                 | Non-secure              |
|--------|----------------------------------------|-------------------------|
| ITCM   | 0x00000000-0x0001FBFF code             | 0x00020000-0x0003FFFF   |
|        | 0x0001FC00-0x0001FFFF non-secure callable veneers |              |
| DTCM   | 0x30000C00-0x3001FFFF (secure alias)   | 0x20020000-0x2003FFFF   |

DTCM 0x0000-0x0BFF is left to the bootloader. `tzm_config.c` programs the SAU
and the ITCM/DTCM gate units (TGU) to match.

Prepare the Demo
===============
1.  Connect a USB Type-C cable between the host PC and the MCU-Link USB port on the target board.
2.  Open a serial terminal with the following settings:
    - 115200 baud rate
    - 8 data bits
    - No parity
    - One stop bit
    - No flow control
3.  Build hello_world_ns with sysbuild: it builds hello_world_s first. Both images run from
    the TCMs (device linker scripts `_ram_s.ld` and `_ram_ns.ld`).
    ```
    west build -b imxrtl345mb examples/trustzone_examples/hello_world_ns -Dcore_id=cm55_core0 --sysbuild
    ```
4.  Load `hello_world_ns/hello_world_tz_cm55_core0.elf` from the build directory: it holds both
    images and starts at the secure reset handler.

Running the demo
===============
The log below shows the output of the demo in the terminal window:
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
Hello from secure world!
Entering normal world.
Welcome in normal world!
This is a text printed from normal world!
Comparing two strings in secure world
String 1: Test1
String 2: Test2
Both strings are not equal!
Testing NS callback with scalar argument...
Input string: 'Hello TrustZone!'
String length calculated in Secure world: 16
NS callback received scalar result from Secure world: 16
GetStringLength_NSE return value: 16
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
