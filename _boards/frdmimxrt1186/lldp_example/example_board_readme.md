Hardware requirements
=====================
- USB cable (OpenSDA / debug UART)
- FRDM-IMXRT1186 board
- A second LLDP capable device (switch or PC) connected to Ethernet port 1 or 2
- Personal Computer

Board settings
==============
No special settings are required. The example uses the switch ports `swp1` and
`swp2` (see `LLDP_BOARD_PORT_BITMAP` in `lldp_board_config.h`).

Prepare the Demo
================
1.  Connect the USB cable between the PC and the debug USB port of the board.
2.  Open a serial terminal: 115200 baud, 8 data bits, no parity, one stop bit, no flow control.
3.  Connect an Ethernet cable to port 1 or 2.
4.  Download the program to the board and reset it.

Running the demo
================
The terminal shows a start banner. The board then sends an LLDPDU on each port that is
up, every 30 seconds, and immediately after a link comes up.

Check on the peer (Linux example):
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
$ sudo lldpcli show neighbors
Interface:    eth0, via: LLDP
  Chassis:
    ChassisID:    mac 00:04:9f:04:11:87
    SysName:      frdmimxrt1186
    SysDescr:     NXP FRDM-IMXRT1186 - lldpd 1.0.19 (FreeRTOS)
    Capability:   Bridge, on
  Port:
    PortID:       ifname swp1
    PortDescr:    FRDM-IMXRT1186 switch port 1
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Shell (type `help` for the list):
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
lldpcli> show neighbors
lldpcli> show statistics summary
lldpcli> configure lldp tx-interval 10
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Debug build
===========
Set `LLDP_DBG_SUPPORT_VAL` to 1 in `reconfig.cmake` for verbose NETC traces and the PHY
scan / MAC statistics helpers of `lldp_oshw_netc.c`.

Return codes
============
The hardware layer returns `lldp_oshw_status_t` (`lldp_oshw.h`); `lldp_oshw_strerror()`
turns a code into text. Every init stage prints its name and code when it fails, for
example `[lldp_oshw] PHY init failed: ERR_PHY`.

Porting to another board
========================
Provide `lldp_board_config.h` (ports, PHY addresses, MAC, ring sizes) and
`lldp_board_netc.h` (MII mode, PHY driver) in `_boards/<board>/lldp_example`, plus
`reconfig.cmake`, `app.h` and `hardware_init.c`. `lldp_oshw_netc.c`, the PAL and lldpd
stay unchanged.
