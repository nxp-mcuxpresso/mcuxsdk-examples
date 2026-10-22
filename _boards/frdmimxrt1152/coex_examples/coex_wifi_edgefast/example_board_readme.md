## Overview

This document provides step-by-step procedures to build and test the coex example
(Wi-Fi + BLE, edgefast_open based) on the FRDM-IMXRT1152 board, and instructions for
running the included sample application.

### Hardware requirements

- Type-C USB cable
- FRDM-IMXRT1152 board (on-board u-blox MAYA-W276 / IW612 Wi-Fi + BT module)
- Personal Computer

### Board settings

The FRDM-IMXRT1152 board has a hard-mounted MAYA-W276 (NXP IW612) Wi-Fi/BT module
(soldered on-board, no M.2 connector). It is selected by default in
`_boards/frdmimxrt1152/coex_examples/coex_wifi_edgefast/prj.conf`:

> `CONFIG_MCUX_COMPONENT_component.wifi_bt_module.IW61X=y`
> `CONFIG_MCUX_COMPONENT_component.wifi_bt_module.board_ubx_maya_w276=y`

Wi-Fi runs over USDHC1 (SDIO). BT HCI runs on LPUART8 (with HW flow control). The
Wi-Fi/BT reset, power-down and device-wake signals are driven as outputs through
the on-board PCAL6524 I2C expander; the module's wake-host and reset-indication
signals are sensed as inputs through the same expander.

#### Power Supply

The board's main 5V rail (5V_SYS) can be sourced from one of three inputs, selected
by the J15 jumper header (2x4 pin):

| J15 pins      | 5V source                        |
| ------------- | --------------------------------- |
| 1-2 (default) | DC barrel connector (J6)          |
| 3-4           | USB-OTG Type-C port               |
| 5-6           | MCU-Link debug Type-C port (J13)  |

By default J15 is shorted at 1-2, so 5V_SYS is only powered from the DC barrel
connector (J6). This example powers and programs the board through the MCU-Link
USB port (see "Prepare the Demo" below), so **move the J15 jumper from the default
1-2 position to 5-6** before connecting the Type-C USB cable; otherwise 5V_SYS is
not powered and the board will not boot, even though the MCU-Link USB port
enumerates/connects.

#### Hardware Rework Guide for FRDM-IMXRT1152

Because this example uses Wi-Fi together with BLE, **both** the Wi-Fi-side and the
BT-side board rework below are required (the Wi-Fi-only rework is shared with the
`wifi_examples`; the BT UART rework is shared with the edgefast_open `shell`
example on this board):

**1. Enable the on-board Wi-Fi/BT module (SDIO mux + I/O power):**
- Wi-Fi SDIO bus routing:
  - J22: Move jumper from position 1-2 to 2-3 (routes the USDHC1 SDIO bus to the
    MAYA-W276 module instead of the SD card slot)
- Module I/O power supply (required for both the Wi-Fi and BT sides of the module):
  - J19: Place jumper to enable 1.8V I/O power supply for the module

  > The module's main 3.3V power rail (WL_3V3) is hard-wired to the board's main
  > 3.3V rail through a ferrite bead, so it is always present once the board is
  > powered - no jumper rework is needed for it. J19 only selects the shared
  > SDIO/VIO reference voltage (1.8V vs. 3.3V) used by the module's I/O pins.

**2. PCAL6524 control signals (connect the on-board PCAL6524 I2C IO expander to
the module's reset/wake/control lines):**

Short the following solder jumpers (open by default):

| Type          | Component | Action | Function                                                |
| ------------- | --------- | ------ | -------------------------------------------------------- |
| Solder jumper | SJ4       | Short  | Connect BT_DEV_WAKE from the PCAL6524 expander to the module |
| Solder jumper | SJ12      | Short  | Connect PDn from the PCAL6524 expander to the module         |
| Solder jumper | SJ19      | Short  | Connect RST_IND from the module to the PCAL6524 expander     |
| Solder jumper | SJ20      | Short  | Connect BT_WAKE_B from the module to the PCAL6524 expander   |
| Solder jumper | SJ21      | Short  | Connect WIFI_WAKE_B from the module to the PCAL6524 expander |
| Solder jumper | SJ22      | Short  | Connect WL_DEV_WAKE from the PCAL6524 expander to the module |
| Solder jumper | SJ23      | Short  | Connect BT_RST# from the PCAL6524 expander to the module     |
| Solder jumper | SJ24      | Short  | Connect WL_RST# from the PCAL6524 expander to the module     |

> The BT reset line (BT_RST#, PCAL6524 P0_5) and Wi-Fi reset line (WL_RST#, P0_4) are
> asserted/de-asserted in software via the on-board PCAL6524 I2C expander
> (`BOARD_WIFI_BT_Enable()` in `_boards/frdmimxrt1152/wifi_bt_config.c`). The jumper rework
> above physically routes those reset/UART/SDIO nets to the module.

**3. Bluetooth UART (route LPUART8 to the module, free it from the on-board
RS-485 transceiver):**

Short the following solder jumpers and remove the following components (open/mounted
by default):

| Type          | Component | Action | Function                                                |
| ------------- | --------- | ------ | -------------------------------------------------------- |
| Solder jumper | SJ3       | Short  | Connect LPUART8 (RXD/TXD/RTS/CTS) to the module         |
| Solder jumper | SJ6       | Short  | Connect LPUART8 (RXD/TXD/RTS/CTS) to the module         |
| Solder jumper | SJ7       | Short  | Connect LPUART8 (RXD/TXD/RTS/CTS) to the module         |
| Solder jumper | SJ10      | Short  | Connect LPUART8 (RXD/TXD/RTS/CTS) to the module         |
| Resistor      | R470      | Remove | Disconnect the on-board RS-485 transceiver from LPUART8 |
| Resistor      | R471      | Remove | Disconnect the on-board RS-485 transceiver from LPUART8 |
| Solder jumper | SJ38      | Remove | Disconnect the on-board RS-485 transceiver from LPUART8 |
| Solder jumper | SJ43      | Remove | Disconnect the on-board RS-485 transceiver from LPUART8 |
| Solder jumper | SJ46      | Remove | Disconnect the on-board RS-485 transceiver from LPUART8 |

**NOTE:**

1. To ensure the LITTLEFS flash region is clean, erase all flash sectors before downloading.
2. After flashing to QSPI flash and booting from it, reset the board by pressing SW1
   (or power cycle) to run the application.
3. Independent NB (BT) firmware download over UART is used, followed by Wi-Fi firmware
   download over SDIO (coex middleware `coex_controller_init()`).

## Build and flash

Prerequisites:
- CMake (version >=3.24)
- Ninja (version >=1.12)
- ARM GCC Toolchain (**only ARM GCC is supported**)
- Python3 (version >=3.6)

### Building

Modify `examples/coex_examples/coex_wifi_edgefast/app_config.cmake` to generate different
coexistence images.

| coexistence images | CONFIG_WIFI | CONFIG_BLE | Simulation Case  |
| ------------------ | ----------- | ---------- | ---------------- |
| WiFi + BLE         | 1           | 1          | Matter over WiFi |

Macros related to Wi-Fi supplicant:

|   Wi-Fi supplicant   | CONFIG_WPA_SUPPLICANT |
| -------------------- | --------------------- |
| embedded supplicant  | 0                     |
| wpa supplicant       | 1 (default)           |

> flexspi_nor_debug:
```bash
$ cd <sdk root>
$ west build -b frdmimxrt1152 examples/coex_examples/coex_wifi_edgefast --toolchain armgcc --config flexspi_nor_debug -d coex_wifi_edgefast
```

> flexspi_nor_release:
```bash
$ cd <sdk root>
$ west build -b frdmimxrt1152 examples/coex_examples/coex_wifi_edgefast --toolchain armgcc --config flexspi_nor_release -d coex_wifi_edgefast
```

**NOTE:**

> 1. ```-d coex_wifi_edgefast``` -> Specify the generated project path. Can name it as needed.
> 2. Find coex_wifi_edgefast.elf / coex_wifi_edgefast.bin in the coex_wifi_edgefast folder.
> 3. Only ARM GCC is supported to build the coex application.
> 4. CSI and NET_MONITOR are disabled by default due to RAM limitation. To test CSI and
>    NET_MONITOR, enable them and disable enterprise in
>    `middleware/wireless/coex/src/configs/mimxrt1152/wifi/wifi_config.h`:
>    ```
>    #define CONFIG_CSI 1
>    #define CONFIG_NET_MONITOR 1
>    #define CONFIG_WPA_SUPP_CRYPTO_ENTERPRISE 0
>    #define CONFIG_WPA_SUPP_CRYPTO_AP_ENTERPRISE 0
>    ```

### Flash Binaries

```bash
J-Link> loadbin C:\xxx\coex_wifi_edgefast.bin, 0x30000000
```

## Run

### Prepare the Demo

1. Connect a Type-C USB cable between the PC host and the MCU-Link USB port on the board.
2. Open a serial terminal with the following settings:
   - 115200 baud rate
   - 8 data bits
   - No parity
   - One stop bit
   - No flow control
3. Download the program to the target board.
4. Reset the board (press SW1) to begin running the example.

### Running the example

After boot, the `@Coex>` shell prompt appears. Both Wi-Fi (with `wifi ` prefix) and BLE
(`bt `) commands are available, e.g.:

```bash
@Coex> wifi wlan-version
@Coex> wifi wlan-scan
@Coex> bt init
@Coex> bt scan on
```

Refer to the evkcmimxrt1060 / evkbmimxrt1170 coex_wifi_edgefast board readme for the full
list of Wi-Fi and BLE command usage examples.
