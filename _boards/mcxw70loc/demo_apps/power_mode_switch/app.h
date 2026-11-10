/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef _APP_H_
#define _APP_H_

#define APP_MODE_NAME_ARRAY                                                                                              \
    {                                                                                                                    \
        "Active", "Sleep1", "DeepSleep1", "DeepSleep2", "DeepSleep3", "DeepSleep4", "PowerDown1", "PowerDown2", \
            "PowerDown3", "PowerDown4", "DeepPowerDown1", "DeepPowerDown2"                                         \
    }

#define APP_MODE_DESC_ARRAY                                                                                              \
    {                                                                                                                    \
        "Active: Normal run mode.",                                                                                     \
            "Sleep1: Core, platform, peripheral clocks and radio domain enter sleep mode.",                            \
            "DeepSleep1: Core, platform, peripheral clocks and radio domain enter deep sleep mode.",                   \
            "DeepSleep2: Deep sleep profile with alternate SRAM retention settings.",                                   \
            "DeepSleep3: Deep sleep profile with reduced SRAM retention settings.",                                     \
            "DeepSleep4: Deep sleep profile with minimum SRAM retention settings.",                                     \
            "PowerDown1: Power down profile with wake domain retained.",                                                \
            "PowerDown2: Power down profile with main and wake domains in power down.",                                \
            "PowerDown3: Power down profile with radio RAM powered off.",                                               \
            "PowerDown4: Power down profile with radio RAM off and reduced SRAM retention.",                           \
            "DeepPowerDown1: Deep power down profile. Wakeup may restart the application from reset.",                 \
            "DeepPowerDown2: Deep power down profile with the lowest retention settings. On KW43, wakeup restarts through normal boot." \
    }

#define APP_CMC   CMC0
#define APP_LPTMR DEMO_LPTMR_PERIPHERAL
#define APP_WUU   DEMO_WUU_PERIPHERAL
#define APP_SPC   SPC0

#define WUU_WAKEUP_LPTMR_IDX   1U
#define WUU_WAKEUP_BUTTON_NAME BOARD_SW4_NAME
/*
 * WWU wakeup sources (KW43RM Section 45.1.2, Table 336):
 *
 * WWU input indices are defined by the WWU wakeup source mapping and should
 * not be derived from GPIO pin numbers.
 *
 * Relevant mappings:
 *   WUU0_P0  -> PTA0
 *   WUU0_P18 -> PTA5
 *
 * Since SW4 is connected to PTA5, the corresponding WWU wakeup source is
 * WUU0_P18. Therefore, the wakeup index must be configured as 18U rather
 * than BOARD_SW4_GPIO_PIN.
 */
#define WUU_WAKEUP_BUTTON_IDX  (18U)
#define WUU_WAKEUP_BUTTON_FLAG (1UL << WUU_WAKEUP_BUTTON_IDX)

#define APP_LPTMR_IRQ_HANDLER DEMO_LPTMR_IRQHANDLER

/*
 * External voltage domains (KW43RM Table 323, EVD_CFG):
 *   Bit 0: VDD_IO_ABC
 *   Bit 1: VDD_IO_D
 *   Bit 2: VDD_ANA
 *
 * VDD_IO_ABC (bit 0) hosts both the wakeup button SW4 (PTA0) and the debug
 * console (PTC2/PTC3, driven by MCU-Link through a 74AVC4TD245BQ voltage
 * translation buffer). The reference manual also states that VDD_IO_ABC should
 * only be set in EVD_CFG[EVDLPISO] when moving to Deep Power Down, so it is
 * isolated in that mode class only - and even there not when SW4 is the
 * selected wakeup source.
 *
 * VDD_IO_D (bit 1) is never isolated on FRDM-KW43: the board has no separate
 * VDD_IO_D net, so the rail is not independently controllable, and PORTD
 * carries RESET_B (PTD0) and NMI_B (PTD1) on a reset-critical path.
 *
 * VDD_ANA (bit 2) is separately supplied through JP21 and no pin in it is
 * externally driven by this example, so it is isolated in every low-power mode.
 */
#define APP_LP_ISO_DOMAINS_SHALLOW         (0x4U) /* Sleep1, DeepSleep1..4:  VDD_ANA.               */
#define APP_LP_ISO_DOMAINS_POWER_DOWN      (0x4U) /* PowerDown1..4:          VDD_ANA.               */
#define APP_LP_ISO_DOMAINS_DEEP_POWER_DOWN (0x5U) /* DeepPowerDown1..2:      VDD_ANA + VDD_IO_ABC.  */

#define APP_LPTMR_WAKEUP_ISO_DOMAINS         (0x0U) /* LPTMR is internal, no external domain.  */
#define APP_WAKEUP_BUTTON_WAKEUP_ISO_DOMAINS (0x1U) /* SW4 is PTA0, so VDD_IO_ABC.             */

/* KW43 hardware does not provide VBAT or Smart Power Switch. */
#define DEMO_NOT_SUPPORT_WAKEUP_BOOT           1
#define APP_CLEAR_POWER_DOMAIN3_REQUEST        1

/*
 * On KW43 (MW30) the PMC low-power IREF is a shared current reference:
 * it biases OSC32K and it also biases the VDD_SYS_LV always-on domain.
 * Disabling LP_CFG[LP_IREFEN] in Deep Power Down would corrupt
 * VDD_SYS_LV AON, so the board keeps LP_IREF on.
 */
#define DEMO_KEEP_LP_IREF_ENABLED              1

/*
 * KW43 system SRAM partitions (CMC SRAMRET0/SRAMDIS0 register bits):
 *   Bit 0 (RET0/DIS0): SRAM0 lower  (64 KB)
 *   Bit 1 (RET1/DIS1): SRAM0 upper  (64 KB)
 *   Bit 2 (RET2/DIS2): SRAM1         (64 KB)
 *   Bit 3 (RET3/DIS3): SRAM2         (32 KB)
 *   Bit 4 (RET4/DIS4): SRAM3 lower  (16 KB)
 *   Bit 5 (RET5/DIS5): SRAM3 upper  (16 KB)
 *
 * Writing 1 to a RETn bit powers off that SRAM partition in low-power mode.
 *
 * Deep Sleep: default retains 64 KB, reconfigurable to retain full 256 KB.
 * Power Down: max 64 KB retained, reconfigurable to retain fewer banks.
 * Deep Power Down: hardware limits retention to 32 KB, no SRAM config needed.
 */
#define APP_DEEPSLEEP2_SRAM_POWER_MODE (0x38U) /* Power off SRAM2/3, retain SRAM0 and SRAM1 192KB. */
#define APP_DEEPSLEEP3_SRAM_POWER_MODE (0x3CU) /* Power off SRAM1/2/3, retain SRAM0 128KB. */
#define APP_DEEPSLEEP4_SRAM_POWER_MODE (0x3EU) /* Power off upper SRAM0/SRAM1/2/3, retain SRAM0 lower 64KB. */
#define APP_POWERDOWN1_SRAM_POWER_MODE (0x3EU) /* Power off upper SRAM0/SRAM1/2/3, retain SRAM0 lower 64KB. */
#define APP_POWERDOWN2_SRAM_POWER_MODE (0x3EU) /* Power off upper SRAM0/SRAM1/2/3, retain SRAM0 lower 64KB. */
#define APP_POWERDOWN3_SRAM_POWER_MODE (0x3EU) /* Power off upper SRAM0/SRAM1/2/3, retain SRAM0 lower 64KB. */
#define APP_POWERDOWN4_SRAM_POWER_MODE     (0x3FU) /* Power off all SRAM in LP, minimum retention. */
#define APP_DEEPPOWERDOWN1_SRAM_POWER_MODE (0x3EU) /* Retain SRAM0 lower 64KB for partial state restore. */
#define APP_DEEPPOWERDOWN2_SRAM_POWER_MODE (0x3FU) /* Power off all SRAM, wakeup causes Normal Boot. */

#define DEMO_ASSERT_SW_RESET

/* Debug console RX pin: PORTC2 MUX: 3 */
#define DEBUG_CONSOLE_RX_PORT   PORTC
#define DEBUG_CONSOLE_RX_GPIO   GPIOC
#define DEBUG_CONSOLE_RX_PIN    2U
#define DEBUG_CONSOLE_RX_PINMUX kPORT_MuxAlt3
/* Debug console TX pin: PORTC3 MUX: 3 */
#define DEBUG_CONSOLE_TX_PORT   PORTC
#define DEBUG_CONSOLE_TX_GPIO   GPIOC
#define DEBUG_CONSOLE_TX_PIN    3U
#define DEBUG_CONSOLE_TX_PINMUX kPORT_MuxAlt3

void APP_InitDebugConsole(void);
void APP_DeinitDebugConsole(void);
void APP_DeinitWakeupButton(void);
void BOARD_InitHardware(void);

#endif /* _APP_H_ */
