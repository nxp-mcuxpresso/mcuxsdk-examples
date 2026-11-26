# FRDM-MCXW70 Power Manager Test

## Hardware requirements

- Type-C USB cable
- FRDM-MCXW70 Board
- Personal Computer

## Board settings

- No special jumper change is required for the default LPTMR wakeup flow.
- Power Down and Deep Power Down wake through normal boot; this example does not use fast boot or quick boot.

## Prepare the Demo

1. Connect a USB cable between the host PC and the FRDM board J28.
2. Open a serial terminal with the following settings:
   - 115200 baud rate
   - 8 data bits
   - No parity
   - One stop bit
   - No flow control
3. Download the program to the target board.
4. Either press the reset button on your board or launch the debugger in your IDE to begin running the demo.

## Running the demo

The demo uses LPTMR0 as the wakeup source for all framework power states.

The menu retains four modes. Without stronger resource constraints, the default domain settings are:

| Menu mode | MAIN | RF | WAKE |
| --- | --- | --- | --- |
| Sleep | Sleep | Sleep | Active |
| Deep Sleep (DeepSleep0) | DeepSleep | DeepSleep | DeepSleep |
| Power Down (PowerDown0) | PowerDown | PowerDown | DeepSleep |
| Deep Power Down | DeepPowerDown | DeepPowerDown | DeepPowerDown |

Resource constraints are still honored and may keep resources or domains in a shallower state.

For Sleep and Deep Sleep, the application resumes execution after wakeup.

The single-core example keeps NBU in reset and releases its RF low-power request after Sleep and Deep Sleep, so a subsequent entry can select a different RF mode.

For Power Down and Deep Power Down, ROM restarts the application through normal boot, so the banner is printed again after wakeup.

