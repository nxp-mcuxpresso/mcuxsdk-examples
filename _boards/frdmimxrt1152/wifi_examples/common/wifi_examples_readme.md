Hardware requirements
=====================
- Type-C USB cable
- frdmimxrt1152 board
- Personal Computer


Board settings
==============

Power Supply
------------
The board's main 5V rail (5V_SYS) can be sourced from one of three inputs, selected
by the J15 jumper header (2x4 pin):

| J15 pins      | 5V source                        |
| ------------- | --------------------------------- |
| 1-2 (default) | DC barrel connector (J6)          |
| 3-4           | USB-OTG Type-C port               |
| 5-6           | MCU-Link debug Type-C port (J13)  |

By default J15 is shorted at 1-2, so 5V_SYS is only powered from the DC barrel
connector (J6). These examples power and program the board through the MCU-Link
USB port (see "Prepare the Demo" below), so **move the J15 jumper from the default
1-2 position to 5-6** before connecting the Type-C USB cable; otherwise 5V_SYS is
not powered and the board will not boot, even though the MCU-Link USB port
enumerates/connects.

Wi-Fi/BT Module
----------------
The FRDM-IMXRT1152 board has a hard-mounted MAYA-W276 (NXP IW612) Wi-Fi/BT module
(soldered on-board, no M.2 connector). Configure the following jumpers for the
on-board module:

- J22: Move jumper from position 1-2 to 2-3 (routes the USDHC1 SDIO bus to the
  MAYA-W276 module instead of the SD card slot)
- J19: Place jumper to enable 1.8V I/O power supply for the module

> The module's main 3.3V power rail (WL_3V3) is hard-wired to the board's main
> 3.3V rail through a ferrite bead, so it is always present once the board is
> powered - no jumper rework is needed for it. J19 only selects the shared
> SDIO/VIO reference voltage (1.8V vs. 3.3V) used by the module's I/O pins.

Short the following solder jumpers (open by default) to connect the Wi-Fi/BT
reset/wake/control signals between the on-board PCAL6524 I2C IO expander and
the module:

| Type          | Component | Action | Function                                                     |
| ------------- | --------- | ------ | -------------------------------------------------------------- |
| Solder jumper | SJ4       | Short  | Connect BT_DEV_WAKE from the PCAL6524 expander to the module  |
| Solder jumper | SJ12      | Short  | Connect PDn from the PCAL6524 expander to the module          |
| Solder jumper | SJ19      | Short  | Connect RST_IND from the module to the PCAL6524 expander      |
| Solder jumper | SJ20      | Short  | Connect BT_WAKE_B from the module to the PCAL6524 expander    |
| Solder jumper | SJ21      | Short  | Connect WIFI_WAKE_B from the module to the PCAL6524 expander  |
| Solder jumper | SJ22      | Short  | Connect WL_DEV_WAKE from the PCAL6524 expander to the module  |
| Solder jumper | SJ23      | Short  | Connect BT_RST# from the PCAL6524 expander to the module      |
| Solder jumper | SJ24      | Short  | Connect WL_RST# from the PCAL6524 expander to the module      |


Wi-Fi
=====
[readme_modules.md](../readme_modules.md)
