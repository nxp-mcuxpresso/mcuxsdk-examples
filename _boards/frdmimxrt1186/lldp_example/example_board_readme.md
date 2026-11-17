Hardware requirements
=====================
- USB cable (OpenSDA / debug UART)
- FRDM-IMXRT1186 board
- One or two LLDP capable devices (switch, PC, or a second board running this example), connected to the Ethernet connectors J56A (`swp0`) and J56B (`swp2`)
- Personal Computer

Board settings
==============
No special build settings are required. The jumpers are the same as for the other NETC
switch examples of this board:

- J12(1-2) / J13(2-3): ETH0 function via J56A
- J18(1-2) / J17(2-3): ETH2 function via J56B

Ports and connectors
====================
The NETC switch of the MIMXRT1189 has four external ports (0-3) and an internal management
port (4) that the CPU uses to send and receive frames. This board routes two external ports:
the board support code configures RGMII mode and a PHY address only for ports 0 and 2.

| Switch port | Interface name | PHY (MDIO) address | Connector | Used by this example |
|-------------|----------------|--------------------|-----------|----------------------|
| 0 | `swp0` | 0x05 | ETH0, J56A | yes |
| 1 | - | - | not routed on the board | no |
| 2 | `swp2` | 0x04 | ETH2, J56B | yes |
| 3 | - | - | not routed on the board | no |
| 4 | - | - | internal management port (CPU) | LLDP frames to and from lldpd |

~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
  LLDP partner A --- J56A (ETH0) --- PHY 0x05 --- switch port 0 (swp0) --+
                                                                         +-- switch -- port 4 --> CPU (lldpd)
  LLDP partner B --- J56B (ETH2) --- PHY 0x04 --- switch port 2 (swp2) --+
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

Notes:

- The interface name follows the Linux convention for switch ports (`swpN`) and the switch
  port number, so the names are `swp0` and `swp2`. The name is the Port ID that lldpd
  advertises to its neighbors.
- The EtherCAT connectors (J57A, J57B) belong to a different peripheral and are not used by
  this example.
- The port and PHY numbers are set in `lldp_board_config.h` (`LLDP_BOARD_PORT_BITMAP`,
  `LLDP_BOARD_PHY_ADDR_PORT*`).
- Each board derives its MAC address, and with it the Chassis ID, from the unique chip ID, so
  several boards running the same image can be connected to each other. The derived address
  is locally administered and intended for evaluation; set `LLDP_BOARD_MAC_FROM_CHIP_ID` to 0
  in `lldp_board_config.h` to use the fixed address `LLDP_BOARD_EP_MAC_BASE` instead.

Prepare the Demo
================
1.  Connect the USB cable between the PC and the debug USB port of the board.
2.  Open a serial terminal: 115200 baud, 8 data bits, no parity, one stop bit, no flow control.
3.  Connect an Ethernet cable to J56A (`swp0`) or J56B (`swp2`), or both.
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
    ChassisID:    mac 02:85:0a:31:1b:08
    SysName:      frdmimxrt1186
    SysDescr:     NXP FRDM-IMXRT1186 - lldpd 1.0.19 (FreeRTOS)
    Capability:   Bridge, on
  Port:
    PortID:       ifname swp0
    PortDescr:    FRDM-IMXRT1186 switch port 0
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
