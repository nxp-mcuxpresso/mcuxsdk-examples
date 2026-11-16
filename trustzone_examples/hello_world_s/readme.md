# hello_world_s

SECURE VULNERABILITY NOTE:
There is a vulnerability that can affect TrustZone applications that also use floating point unit (CVE-2021-35465). 
The TrustZone examples delivered here do not use floating point, and so they aren't affected. However, 
if TrustZone and FPU are used together, the used compiler should be checked for inbuilt workaround. 
If workaround is not available yet, then the actions described in CVE-2021-35465 should be applied manually.

Actual compilers status for this vulnerability:
MCUX IDE v11.5.0 - fix not available yet
GNU Arm Embedded Toolchain 10.3-2021.07 - fix not available yet
EWARM v9.20.1 - already fixed
ARM MDK v5.35 - check for new Arm compiler v6.17


## Overview
The Hello World demo application provides a sanity check for the new SDK build environments and board bring up. This demo application also utilizes TrustZone, 
so it demonstrates following techniques for TrustZone applications development:
1. Application separation between secure and non-secure part
2. TrustZone environment configuration
3. Exporting secure function to non-secure world
4. Calling non-secure function from secure world
4. Creating veneer table
5. Configuring IAR, MDK, GCC and MCUX environments for TrustZone based projects

## Supported Boards
- [EVK9-MIMX8ULP](../../_boards/evk9mimx8ulp/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [EVK-MIMX8ULP](../../_boards/evkmimx8ulp/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [MIMXRT1180-EVK](../../_boards/evkmimxrt1180/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [FRDM-MIMXRT1186](../../_boards/frdmmimxrt1186/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [EVK-MIMXRT595](../../_boards/evkmimxrt595/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [EVK-MIMXRT685](../../_boards/evkmimxrt685/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [FRDM-MCXN236](../../_boards/frdmmcxn236/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [FRDM-MCXN947](../../_boards/frdmmcxn947/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [FRDM-MCXN947T](../../_boards/frdmmcxn947t/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [FRDM-MCXW71](../../_boards/frdmmcxw71/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [MCX-W71-EVK](../../_boards/mcxw71evk/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [KW45B41Z-EVK](../../_boards/kw45b41zevk/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [KW45B41Z-LOC](../../_boards/kw45b41zloc/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [KW47-EVK](../../_boards/kw47evk/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [LPCXpresso55S06](../../_boards/lpcxpresso55s06/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [LPCXpresso55S16](../../_boards/lpcxpresso55s16/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [LPCXpresso55S36](../../_boards/lpcxpresso55s36/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [LPCXpresso55S69](../../_boards/lpcxpresso55s69/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [MCIMX93AUTO-EVK](../../_boards/mcimx93autoevk/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [MCIMX93-EVK](../../_boards/mcimx93evk/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [FRDM-IMX93W](../../_boards/frdmimx93w/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [MCIMX93-QSB](../../_boards/mcimx93qsb/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [MCX-N5XX-EVK](../../_boards/mcxn5xxevk/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [MCX-N9XX-EVK](../../_boards/mcxn9xxevk/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [MCX-W72-EVK](../../_boards/mcxw72evk/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [MIMXRT685-AUD-EVK](../../_boards/mimxrt685audevk/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [KW47-LOC](../../_boards/kw47loc/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [MCXW72-LOC](../../_boards/mcxw72loc/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [FRDM-MCXW72](../../_boards/frdmmcxw72/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [FRDM-IMXRT700](../../_boards/frdmimxrt700/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [FRDM-MCXW23](../../_boards/frdmmcxw23/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [MCXW23-EVK](../../_boards/mcxw23evk/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [FRDM-KW43](../../_boards/frdmkw43/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- [FRDM-MCXW70](../../_boards/frdmmcxw70/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- FRDM-MCXL255
- MIMXRT700-EVK
- [FRDM-MCXA577](../../_boards/frdmmcxa577/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)
- IMX943-EVK
- [FRDM-MCXA287](../../_boards/frdmmcxa287/trustzone_examples/hello_world/hello_world_s/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
