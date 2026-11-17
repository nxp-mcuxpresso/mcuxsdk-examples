# lldpd_freertos

## Overview

This example runs **lldpd 1.0.19** (the open-source LLDP daemon) on FreeRTOS on the Ethernet
switch of an NXP i.MX RT device, and adds a small command line with the familiar `lldpcli` commands.

LLDP (Link Layer Discovery Protocol, IEEE 802.1AB) lets a network device tell its neighbors who it is
and on which port it is connected, and learn the same from them. Typical uses: finding which switch
port a device is plugged into, checking cabling, inventory.

With this example the board:

- **announces itself** on each active Ethernet port (chassis ID, port ID, system name,
  description, capabilities, TTL) every 30 seconds, and immediately when something changes;
- **learns its neighbors** from the LLDP frames it receives and keeps them in a table until they expire;
- lets you **inspect and configure** all of this from the serial console.

The protocol logic is the unchanged upstream lldpd. Everything it needs from an operating system or
from hardware is provided by this example and by the middleware in `middleware/lldpd`
(read `middleware/lldpd/freertos/README.md` for the design, supported LLDP features and limits).

## Supported LLDP features (short version)

| Supported | Not supported |
|-----------|---------------|
| LLDP send and receive (IEEE 802.1AB) | 802.1 / 802.3 organizationally specific TLVs, LLDP-MED, custom TLVs |
| Chassis ID, Port ID, TTL, Port Description, System Name, System Description, System Capabilities (Bridge) | Management Address TLV (no IP stack in the example) |
| Neighbor table with ageing, statistics, per-port enable/disable | CDP / EDP / FDP / SONMP, SNMP, real `lldpcli`, IEEE 802.1AB fast-start burst |

Reasons and details: `middleware/lldpd/freertos/README.md`, section 2.

## Hardware supported

| Item | Detail |
|------|--------|
| Board | FRDM-IMXRT1186 (MIMXRT1189, CM33) |
| Network | NETC embedded switch, external ports `swp0` and `swp2` (RGMII, 1 Gbit/s); switch ports 1 and 3 are not routed on the board |
| PHY | Motorcomm YT8521 (one per port), auto-negotiation; MDIO address 0x05 for `swp0`, 0x04 for `swp2` |
| Connectors | `swp0`: ETH0 (J56A); `swp2`: ETH2 (J56B). The EtherCAT connectors (J57A, J57B) are not used. |
| CPU connection | internal management port: the CPU sends and receives LLDP frames through the NETC management endpoint (ENETC1 PSI0) |
| Console | LPUART debug console (115200 8N1) via the debug USB port |

The table of switch ports, PHY addresses and connectors, with a wiring diagram, is in
`_boards/frdmimxrt1186/lldp_example/example_board_readme.md`.

The code is separated so that another board with the same NETC switch only needs its own board
files (see [Porting to another board](#porting-to-another-board)).

## How it works (one page)

```
  Ethernet cable                                                    serial terminal
       |                                                                  |
  +----v-----+  RGMII  +-----------------+  mgmt port   +---------------+  |
  | YT8521   +---------> NETC switch     +-------------->  NETC endpoint|  |
  | PHY x2   <---------+ (swp0, swp2)    <--------------+  (CPU side)   |  |
  +----------+         +-----------------+              +-------+-------+  |
                                                                 |          |
              lldp_oshw_netc.c  (hardware layer, lldp_oshw.h API)|          |
  ===============================================================|==========|====
                                                                 |          |
   +-------------------------------------------------------------v--+  +----v-------+
   | middleware/lldpd                                               |  | shell task |
   |  PAL poll loop  <->  lldpd engine (build/parse LLDPDUs,        |  | lldp_shell |
   |  (lldp_pal.c)        neighbor table, timers, statistics)       |<-+ .c         |
   +-------------------------------^--------------------------------+  +------------+
                                   |  lldp_pal_lock() protects the lldpd data
                          lldp task (lldpd_freertos.c)
                          FreeRTOS hooks (lldp_event.c)
```

1. **Receive.** The switch is told to send frames for the LLDP group addresses (`01-80-C2-00-00-0E`,
   `-03`, `-00`) to the CPU instead of forwarding them. The poll loop reads them, hands each to
   lldpd, which decodes it and updates the neighbor table.
2. **Transmit.** Every 30 seconds (and after a link-up, a new neighbor, or a configuration change)
   lldpd builds an LLDPDU and the hardware layer sends it out of the port.
3. **Link changes.** The PHYs are polled once per second. Link up: the board sends a frame. Link down: the
   neighbors of that port are removed.
4. **Shell.** The shell reads the same lldpd data and changes its configuration. Both tasks use a
   mutex (`lldp_pal_lock()`) because lldpd is not thread safe.

## Tasks

| Task | Created in | Priority | Stack | Purpose |
|------|------------|----------|-------|---------|
| `lldp` | `lldpd_freertos.c` | idle + 2 | 16 KB | `lldpd_main()` -> PAL poll loop (every 10 ms: receive, transmit, link check, ageing) |
| `shell` (init only) | `lldpd_freertos.c` | idle + 1 | 2 KB | sets up the shell, then suspends itself |
| SDK shell task | SDK shell component | SDK default | `CONFIG_SHELL_TASK_STACK_SIZE` (6 KB) | reads the console, runs the commands |

## Files

### Application (`examples/lldp_example/`)

| File | What it does | Read it when |
|------|--------------|--------------|
| `lldpd_freertos.c` | `main()`: board init, creates the tasks, starts the scheduler. `lldp_task()`: registers the log callback (lldpd messages -> console) and calls `lldpd_main()`. Also the stack-overflow hook and a HardFault handler that prints PC/LR/fault registers. | you want to see how everything starts |
| `lldp_event.c` | The four OS hooks of the PAL for FreeRTOS: `lldp_pal_tick_ms()`, `lldp_pal_yield_ms()`, `lldp_pal_lock()`, `lldp_pal_unlock()` (recursive mutex). Static memory for the idle and timer tasks. | you port to another RTOS |
| `lldp_oshw.h` | The hardware API the PAL calls: init, send, receive poll, port info, error codes. Board and OS independent. | you port to other hardware |
| `lldp_oshw_netc.c` | Implementation of `lldp_oshw.h` for the NETC switch: MDIO, PHY init and link wait, switch and endpoint setup, management TX/RX rings, steering of LLDP frames to the CPU, TX copy and cache handling, RX copy-out, debug helpers. | you debug frames that are not sent/received |
| `lldp_priv_stubs.c` | Empty or failing versions of OS functions that upstream lldpd still references (`priv_*`, `pipe`, `vfork`, control socket). Also `priv_gethostname()` (System Name) and `_gettimeofday()` (seconds since boot - lldpd needs it to age out neighbors). | the linker complains about a missing POSIX function |
| `lldp_shell.c` / `lldp_shell.h` | The `lldpcli`-like command line (see below). Reads lldpd structures directly under the lock. | you add or change a command |
| `CMakeLists.txt` | Build: lists the sources, include paths, compile definitions, builds `middleware/lldpd` as a library (`add_subdirectory`) and links it. | you add a source file |
| `Kconfig` | Defines the example option `LLDP_SHELL_SUPPORT`. | you add an option |
| `prj.conf` | Selects the SDK components and sets their parameters (see below). | you change features or sizes |
| `example.yml` | Registers the example in the SDK: name, description, readme files, supported boards and toolchain configurations. | you add a board or toolchain |

### Board (`examples/_boards/frdmimxrt1186/lldp_example/`)

| File | What it does |
|------|--------------|
| `lldp_board_config.h` | All board facts: active ports (`LLDP_BOARD_PORT_BITMAP`), PHY addresses, MAC address source (unique chip ID, with a fixed fallback), ring and buffer sizes, timeouts, **texts advertised in the TLVs** (system name/description, port name and description formats), `uname()` strings, debug switch. |
| `lldp_board_netc.h` | SDK-dependent NETC settings: MII mode/speed/duplex, PHY driver, EMDIO clock. |
| `reconfig.cmake` | Linker symbols for the lldpd heap (`__heap_size__`, 32 KB) and main stack, NETC compile macros, `LLDP_DBG_SUPPORT_VAL`. |
| `cm33/app.h`, `cm33/hardware_init.c` | `BOARD_InitHardware()`: MPU, pins (RGMII, MDIO), clocks, debug console, NETC IERB. |
| `cm33/reconfig.cmake` | Core specific build settings: switches the flash boot header on again (`XIP_BOOT_HEADER_ENABLE=1`; the SDK 26.12 board default is 0). Without it the image has no FCB/XMCD/container, the ROM cannot start it, and the board stays silent. |
| `example_board_readme.md` | Wiring and step-by-step test for this board. |

### Middleware (`middleware/lldpd/`)

The protocol engine and the PAL are described in `middleware/lldpd/freertos/README.md`: directory structure,
what is used from lldpd, what was replaced, what was added, and every PAL file.

## Configuration

### `prj.conf` (what is built)

`prj.conf` is a list of Kconfig symbols: `=y` adds an SDK component, `=n` removes it, a number sets a
parameter.

| Symbol(s) | Meaning |
|-----------|---------|
| `..._middleware.freertos-kernel=y`, `...cm33_non_trustzone=y`, `...heap_4=y` | FreeRTOS kernel for the CM33 non-secure core with `heap_4` |
| `CONFIG_configTOTAL_HEAP_SIZE=65536` | FreeRTOS heap (task stacks and RTOS objects). lldpd does **not** use it; it uses the C heap (32 KB, `reconfig.cmake`) |
| `CONFIG_MCUX_PRJSEG_middleware.freertos-kernel.generated_config=y`, `CONFIG_configUSE_RECURSIVE_MUTEXES=y`, `CONFIG_configMAX_PRIORITIES`, `CONFIG_configTICK_RATE_HZ`, ... | the FreeRTOS configuration comes from Kconfig and the board `FreeRTOSConfigBoard.h`; the example has no `FreeRTOSConfig.h`. The recursive mutex is used by `lldp_pal_lock()` |
| `CONFIG_configSUPPORT_STATIC_ALLOCATION=y` | needed for the mutex and idle/timer task memory in `lldp_event.c` |
| `CONFIG_configCHECK_FOR_STACK_OVERFLOW=y` | enables `vApplicationStackOverflowHook()` |
| `..._component.osa=y`, `...osa_free_rtos=y` | OS abstraction layer used by the shell component |
| `..._driver.netc=y`, `..._component.phyyt8521=y` | NETC switch / endpoint / MDIO driver and the PHY driver |
| `..._component.silicon_id=y` | unique chip ID, used to derive the MAC address (`LLDP_BOARD_MAC_FROM_CHIP_ID`) |
| `..._utility.debug_console=y` + `...transfer_non_blocking=y` | console on the LPUART, non-blocking so `PRINTF` never stalls the LLDP task |
| `CONFIG_DEBUG_CONSOLE_RX_ENABLE=n` | the shell owns the serial input |
| `CONFIG_DEBUG_CONSOLE_DISABLE_RTOS_SYNCHRONIZATION=y` | `PRINTF` must not block |
| `CONFIG_LLDP_SHELL_SUPPORT=y` | build the shell (see Kconfig) |
| `CONFIG_SHELL_TASK_STACK_SIZE=6144` | stack of the SDK shell task; smaller values overflow in the `show` commands |

### `Kconfig`

Defines one option, `LLDP_SHELL_SUPPORT` (default `y`). It selects the SDK shell component. `CMakeLists.txt`
turns it into the C macro `LLDP_SHELL_SUPPORT` (1 or 0). Set it to `n` for a smaller image that runs lldpd
only (no console input).

### Other tuning points

| Where | What |
|-------|------|
| `lldp_board_config.h` | `LLDP_BOARD_PORT_BITMAP` (which ports), `LLDP_BOARD_SYSTEM_NAME/DESC`, port name/description format, `LLDP_BOARD_LINK_WAIT_MS` (start-up wait for link, default 5 s) |
| `lldp_board_config.h` | `LLDP_BOARD_MAC_FROM_CHIP_ID` (default 1): the base MAC address, and with it the Chassis ID, is derived from the unique chip ID, so boards running the same image get different addresses. The result is a locally administered address meant for evaluation. For a product, set it to 0 and use your own address in `LLDP_BOARD_EP_MAC_BASE`. |
| `lldp_oshw_netc.c` | `LLDP_OSHW_USE_FDB`: 1 = static FDB entries (default, validated), 0 = ingress port filter (not validated: LLDP frames are also forwarded to the other port) |
| `reconfig.cmake` | `LLDP_DBG_SUPPORT_VAL=1`: verbose NETC traces, PHY scan, MAC counters, lldpd debug messages |
| shell | `configure lldp tx-interval`, `tx-hold`, `status` (run time) |

## Shell commands

Open a terminal (115200 8N1). The prompt is `lldpcli> `. Syntax and output labels follow `lldpcli` of
lldpd 1.0.19; `<list>` is a comma separated list of interface names or port numbers, for example `swp0,swp2`.

| Command | Description |
|---------|-------------|
| `show neighbors [ports <list>] [summary\|details]` | learned neighbors, per port |
| `show interfaces [ports <list>] [summary\|details]` | local ports: link, administrative status, port ID, MAC |
| `show chassis` | local chassis (chassis ID, name, description, capabilities) |
| `show statistics [ports <list>] [summary]` | Transmitted, Received, Discarded, Unrecognized, Ageout, Inserted, Deleted |
| `show configuration` | lldpd settings (intervals, overrides, paused, agent type) |
| `configure lldp tx-interval <1-3600>` | transmit interval in seconds (TTL = interval x hold) |
| `configure lldp tx-hold <1-100>` | hold multiplier |
| `configure [ports <list>] lldp status <rx-and-tx\|rx-only\|tx-only\|disabled>` | per-port administrative status |
| `configure system hostname\|description\|chassisid <text>` | override System Name, System Description, Chassis ID |
| `unconfigure system hostname\|description\|chassisid` | back to the board default |
| `update` | rebuild local data and send an LLDPDU on all ports now |
| `pause`, `resume` | stop / restart sending |

Example session:

```
lldpcli> show interfaces
-------------------------------------------------------------------------------
LLDP interfaces:
-------------------------------------------------------------------------------
Interface:    swp0
  Link:         up
  Administrative status: rx-and-tx
  Chassis:
  ChassisID:    mac: 02:85:0a:31:1b:08
  ...
lldpcli> show neighbors
lldpcli> show statistics summary
lldpcli> configure lldp tx-interval 10
lldpcli> configure ports swp2 lldp status rx-only
lldpcli> configure system hostname lab-board-1
lldpcli> update
```

## How to learn neighbors (step by step)

A neighbor is learned when an LLDP frame from another device arrives on an active port.

1. Connect `swp0` or `swp2` to a device that sends LLDP: a managed switch with LLDP enabled, a Linux PC
   running `lldpd`, or a second board running this example.
2. Reset the board. Wait for `lldpd FreeRTOS example` and the `lldpcli>` prompt. The link is polled; the
   board sends its first LLDPDU when the link is up.
3. Run `show neighbors`. An entry appears within one transmit interval of the peer (default 30 s). The peer
   answers quickly when it sees the board, because lldpd sends right away on a new neighbor.
4. If nothing appears, check `show interfaces` (Link up?), `show statistics` (Received increasing? Discarded
   or Unrecognized?), and that the peer has LLDP enabled on that port. Peers often send to the
   `01-80-C2-00-00-0E` address; some devices use `-03` or `-00`, which are also received.
5. A neighbor disappears after its TTL (interval x hold of the **peer**, default 120 s), or at once if the
   link goes down or the peer sends a TTL 0 frame.

Test with a Linux PC:

```
$ sudo lldpcli show neighbors          # PC sees the board
Interface:    eth0, via: LLDP
  Chassis:
    ChassisID:    mac 02:85:0a:31:1b:08
    SysName:      frdmimxrt1186
    SysDescr:     NXP FRDM-IMXRT1186 - lldpd 1.0.19 (FreeRTOS)
    Capability:   Bridge, on
  Port:
    PortID:       ifname swp0
    PortDescr:    FRDM-IMXRT1186 switch port 0
```

## Build and run

```
west build -p always -b frdmimxrt1186 mcuxsdk/examples/lldp_example \
    --toolchain armgcc -Dcore_id=cm33 --config flexspi_nor_debug
```

Supported configurations: see `example.yml` (`armgcc`: `flexspi_nor_debug`, `flexspi_nor_release`). Both run
from QSPI flash (XIP) with data in the on-chip RAM; the HyperRAM configurations are not supported.
Flash, reset, and open the terminal; the board and wiring are described in
`_boards/frdmimxrt1186/lldp_example/example_board_readme.md`.

Debug build: set `LLDP_DBG_SUPPORT_VAL` to 1 in the board `reconfig.cmake` for verbose NETC traces and
lldpd debug messages.

Errors: the hardware layer returns `lldp_oshw_status_t` (`lldp_oshw.h`); an init stage that fails prints
its name and code, for example `[lldp_oshw] PHY init failed: ERR_PHY`.

## Porting to another board

Same NETC switch (for example MIMXRT1180-EVK): add `examples/_boards/<board>/lldp_example/` with
`lldp_board_config.h`, `lldp_board_netc.h`, `reconfig.cmake`, `<core>/app.h`,
`<core>/hardware_init.c`, `example_board_readme.md`; add the board to `boards:` in `example.yml`; adjust
the PHY and core symbols in `prj.conf` if they differ. `lldp_oshw_netc.c`, the PAL and lldpd do not change.

Different network hardware: write a new implementation of `lldp_oshw.h`. See `middleware/lldpd/freertos/README.md`,
section 9.

## Supported Boards

- [FRDM-IMXRT1186](../../_boards/frdmimxrt1186/lldp_example/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
