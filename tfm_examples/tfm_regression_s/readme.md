# tfm_regression_s

## Overview
The Trusted Firmware M (TF-M) regression test application provides testing of the TF-M core and its RoT services:
 - Secure Storage Service
 - Attestation Service
 - Crypto Service
 - TF-M Audit Log Service
 - Platform Service
 
NOTE: The TF-M main() functions have a non-standard location:
       - Secure main() is in the tf-m\secure_fw\spm\cmsis_psa\main.c file.
       - Non-Secure main() is in the tf-m-tests\app\main_ns.c file.

Workspace structure:
- *tfm_s_crypto_client*: Project creating the static library required by the secure processing environment (S)
- *tfm_s_reg_suites*: Project creating the static library of secure regression test suite (S)
- *tfm_regression_s*: Project running in the secure processing environment (S)
- *tfm_regression_ns*: Project running in the non-secure processing environment (NS)

## Supported Boards
- [FRDM-MCXN236](../../_boards/frdmmcxn236/tfm_examples/tfm_regression/tfm_regression_s/example_board_readme.md)
- [FRDM-MCXN947](../../_boards/frdmmcxn947/tfm_examples/tfm_regression/tfm_regression_s/example_board_readme.md)
- [FRDM-MCXN947T](../../_boards/frdmmcxn947t/tfm_examples/tfm_regression/tfm_regression_s/example_board_readme.md)
- [FRDM-RW612](../../_boards/frdmrw612/tfm_examples/tfm_regression/tfm_regression_s/example_board_readme.md)
- [FRDM-RW610FML](../../_boards/frdmrw610fml/tfm_examples/tfm_regression/tfm_regression_s/example_board_readme.md)
- [MCX-N5XX-EVK](../../_boards/mcxn5xxevk/tfm_examples/tfm_regression/tfm_regression_s/example_board_readme.md)
- [MCX-N9XX-EVK](../../_boards/mcxn9xxevk/tfm_examples/tfm_regression/tfm_regression_s/example_board_readme.md)
- [RD-RW612-BGA](../../_boards/rdrw612bga/tfm_examples/tfm_regression/tfm_regression_s/example_board_readme.md)
- [FRDM-MCXA287](../../_boards/frdmmcxa287/tfm_examples/tfm_regression/tfm_regression_s/example_board_readme.md)
- [FRDM-IMXRT700](../../_boards/frdmimxrt700/tfm_examples/tfm_regression/tfm_regression_s/example_board_readme.md)
- [MCIMX93-EVK](../../_boards/mcimx93evk/tfm_examples/tfm_regression/tfm_regression_s/example_board_readme.md)
- [MCXW23-EVK](../../_boards/mcxw23evk/tfm_examples/tfm_regression/tfm_regression_s/example_board_readme.md)
- [KW47-EVK](../../_boards/kw47evk/tfm_examples/tfm_regression/tfm_regression_s/example_board_readme.md)
- [MIMXRT700-EVK](../../_boards/mimxrt700evk/tfm_examples/tfm_regression/tfm_regression_s/example_board_readme.md)
- [FRDM-MCXA577](../../_boards/frdmmcxa577/tfm_examples/tfm_regression/tfm_regression_s/example_board_readme.md)
- [FRDM-MCXW23](../../_boards/frdmmcxw23/tfm_examples/tfm_regression/tfm_regression_s/example_board_readme.md)
- [FRDM-MCXW71](../../_boards/frdmmcxw71/tfm_examples/tfm_regression/tfm_regression_s/example_board_readme.md)
- [MCX-W72-EVK](../../_boards/mcxw72evk/tfm_examples/tfm_regression/tfm_regression_s/example_board_readme.md)
- [MCX-W71-EVK](../../_boards/mcxw71evk/tfm_examples/tfm_regression/tfm_regression_s/example_board_readme.md)
- [FRDM-MCXW72](../../_boards/frdmmcxw72/tfm_examples/tfm_regression/tfm_regression_s/example_board_readme.md)
- [KW45B41Z-EVK](../../_boards/kw45b41zevk/tfm_examples/tfm_regression/tfm_regression_s/example_board_readme.md)
- [FRDM-KW43](../../_boards/frdmkw43/tfm_examples/tfm_regression/tfm_regression_s/example_board_readme.md)
- [FRDM-MCXL255](../../_boards/frdmmcxl255/tfm_examples/tfm_regression/tfm_regression_s/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
