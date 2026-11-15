Hardware requirements
=====================
- Type-C USB cable
- MIMXRT2660-EVK board
- Personal Computer

Board settings
==============
No special board settings are required. The example runs from the XSPI NOR flash (xspi_nor_debug / xspi_nor_release targets).

Prepare the Demo
================
1.  Connect a Type-C USB cable between the PC host and the debug port on the board
2.  Open a serial terminal with the following settings:
    - 115200 baud rate
    - 8 data bits
    - No parity
    - One stop bit
    - No flow control
3.  Use secure project to download the program to target board. Please refer to "TrustZone application debugging" below for details.
4.  Launch the debugger in your IDE to begin running the demo.

Running the demo
================
The board has a single user LED (USER_LED, HSP__GPIO_0 pin 26, driven through an NPN transistor, so it is active high)
and no RGB LED. The demo therefore uses two buttons and this one LED:

- SW1 (VBAT__GPIO pin 4) is the ALLOW button. It is read by the secure world only.
- SW2 (WAKE__GPIO pin 0) is the LED button. It is read by the non-secure world, but only while it is allowed.
- USER_LED is initialized by the secure world and written by the non-secure world, but only while it is allowed.

While SW1 is pressed the secure world hands SW2 and the USER_LED over to the non-secure world (the pins are marked as
non-secure accessible in the GPIO PCNS/ICNS registers). While SW1 is released it takes them back, switches the LED off,
and the non-secure world has no effect on the pins.

The non-secure code turns the LED off while SW2 is pressed, so the result is:

| SW1 (ALLOW) | SW2 (LED button) | USER_LED | Reason                                            |
|-------------|------------------|----------|---------------------------------------------------|
| pressed     | released         | ON       | pins allowed, non-secure world drives the LED on  |
| pressed     | pressed          | OFF      | pins allowed, non-secure world drives the LED off |
| released    | released         | OFF      | pins taken back by the secure world               |
| released    | pressed          | OFF      | pins taken back by the secure world               |

So SW2 alone never turns the LED on: the non-secure world can only use the LED while the secure world allows it.

TrustZone application on this board
===================================
Memory and peripheral protection
--------------------------------
- Peripherals are protected by the TRDC (MAIN and WAKE domains). Secure/non-secure state of a peripheral block is set by
  the NSE bit of the MBC memory block, in addition to the SAU region that covers the peripheral address range.
- The TRDC MBC block index of a peripheral is (peripheral address - subsystem base) / 64 KB. The GPIOs used here are:
  - HSP__GPIO_0 (0x43800000), the USER_LED, in MAIN_MBC1 slave 2 (HSP GPIO), block 0.
  - WAKE__GPIO (0x46210000), SW2, in the WAKE MBC0, block 33 (TZM_WAKE_GPIO_BLOCK).
  - VBAT__GPIO (0x46350000), SW1, in the VBAT block 53 (TZM_VBAT_GPIO_BLOCK).
- Both the SAU regions in tzm_config.c and the TRDC blocks must mark these peripherals as non-secure, or the
  non-secure access ends in a SecureFault (SFSR.AUVIOL) or a bus fault (TRDC denial).
- The GPIO secure/privilege controls PCNS, PCNP, ICNS and ICNP of all GPIO instances are cleared in BOARD_InitTRDC()
  (tzm_config.c). The secure application then sets or clears the non-secure access of SW2 and the USER_LED pins with
  GPIO_EnablePinControlNonSecure() / GPIO_DisablePinControlNonSecure().
- The secure world enables the IOMUXC and GPIO clock gates and configures the pins (BOARD_InitHardware() in the secure
  hardware_init.c). The non-secure BOARD_InitHardware() does nothing, and SystemInit() is overridden because the default
  one touches secure only resources.

Flash layout
------------
- The secure image is at the start of the XSPI NOR flash, the non-secure image starts at 0x6040C000
  (DEMO_CODE_START_NS in the secure reconfig.cmake: NS flash half 0x60400000 + m_app_image_offset 0xC000).
- Linker scripts: devices/RT/RT2660/MIMXRT2663/gcc/MIMXRT2663xxxxx_xspi_nor_s.ld and ..._xspi_nor_ns.ld (GCC),
  and the matching .icf files (IAR).
- With GCC the veneer table (SG veneers) is placed in the ITCM (BOARD_TZM_SG_IN_TCM).

TrustZone Application Development in SDK
----------------------------------------
Every TrustZone based application consists of two independent parts - secure part/project and non-secure part/project.

The secure project is stored in <application_name>\<application_name>_s directory.
The non-secure project is stored in <application_name>\<application_name>_ns directory.

The secure projects always contains TrustZone configuration and it is executed after device RESET. The secure project usually
ends by jump to non-secure application/project.
If IDE allows the two projects in single workspace, the user can also find the project with <application_name>.
This project contains both secure and non-secure projects in one workspace (Keil MDK, IAR) and it allows to user easy transition from
one to another project.

Project Structure
-----------------
The all TrustZone files related to TrustZone are located in trustzone virtual directory. The files are:

- tzm_config.c
- tzm_config.h
- veneer_table.c
- veneer_table.h

File tzm_config.c, tzm_config.h
-------------------------------
This file is used by secure project only. It contains one function BOARD_InitTrustZone(), which configures complete TrustZone
environment. It includes SAU, MPU's, TRDC and some TrustZone related registers from System Control Block.
This function is called from SystemInitHook() function, it means during system initialization.

File veneer_table.c, veneer_table.h
-----------------------------------
This file defines all secure functions (secure entry functions) exported to normal world. This file is located in secure
project only. While header file is used by both secure and non-secure projects. The secure entry functions usually contain
validation of all input parameters in order to avoid any data leak from secure world.

The files veneer_table.h and <application_name>_s_import_lib.o or <application_name>_s_CMSE_lib.o create the connection
between secure and non-secure projects. The library file is generated by linker during compilation of secure project and
it is linked to the non-secure project as any other library.

TrustZone application compilation
---------------------------------
Please compile secure project firstly since CMSE library is needed for compilation of non-secure project.
After successful compilation of secure project, compile non-secure project.

TrustZone application debugging
-------------------------------
- Download both output file into device memory
- Start execution of secure project since secure project is going to be executed after device RESET.

If IDE (Keil MDK, IAR) allows to manage download both output files as single download, the secure project
is configured to download both secure and non-secure output files so debugging can be fully managed
from secure project.

If want to download secure and non-secure binary file into flash, the non-secure binary must be placed at the
non-secure start address 0x6040C000 and the secure binary at the start of the secure flash half.

Device header file and secure/non-secure access to the peripherals
------------------------------------------------------------------
Both secure and non-secure project uses identical device header file. The access to secure and non-secure aliases for all peripherals
is managed using compiler macro __ARM_FEATURE_CMSE.

For secure project using <PERIPH_BASE> means access through secure alias (address bit A28=1),
using <PERIPH_BASE>_NS means access through non-secure alias (address bit A28=0).
For non-secure project using <PERIPH_BASE> means access through non-secure alias (address bit A28=0).
The non-secure project doesn't have access to secure memory or peripherals regions so the secure access is not defined.

Important: all projects of this board are compiled with -mcmse (GCC) / --cmse (IAR), see the board CMakeLists.txt.
With -mcmse the device header maps <PERIPH_BASE> to the secure alias, also in the non-secure project. A non-secure
access through such a base address (for example 0x56210050 for WAKE__GPIO) raises a SecureFault with SFSR = 0x48
(AUVIOL + SFARVALID). For this reason the non-secure app.h of this example uses the <PERIPH_BASE>_NS addresses
(WAKE__GPIO_BASE_NS, HSP__GPIO_0_BASE_NS) explicitly.
