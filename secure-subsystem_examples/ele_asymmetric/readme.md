# ele_asymmetric

## Overview
The ELE asymmetric application provides example how to use SSSAPI to perform asymmetric cryptographic operations.

## Running the demo
The following lines are printed to the serial terminal when the demo program is executed.
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ELE Asymmetric via SSSAPI Example

**** ECDSA with P-521 [opaque key] ****
Init key object...OK
Allocate key object handle...OK
Initialize RNG before key generation...OK
Generate P-521 opaque key pair...OK
Init asymmetric context for signing...OK
Sign message digest...OK
Init asymmetric context for verification...OK
Verify signature...OK
Clean up...OK

**** EdDSA with Curve25519 [transparent key] ****
Init key object...OK
Allocate key object handle...OK
Set Curve25519 key pair...OK
Init asymmetric context for signing...OK
Sign message...OK
Init asymmetric context for verification...OK
Verify signature...OK
Clean up...OK

End of Example with SUCCESS!!

Example end
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

## Supported Boards
- [FRDM-MCXW71](../../_boards/frdmmcxw71/secure-subsystem_examples/ele_asymmetric/example_board_readme.md)
- [MCX-W71-EVK](../../_boards/mcxw71evk/secure-subsystem_examples/ele_asymmetric/example_board_readme.md)
- [KW45B41Z-EVK](../../_boards/kw45b41zevk/secure-subsystem_examples/ele_asymmetric/example_board_readme.md)
- [KW47-EVK](../../_boards/kw47evk/secure-subsystem_examples/ele_asymmetric/example_board_readme.md)
- [MCX-W72-EVK](../../_boards/mcxw72evk/secure-subsystem_examples/ele_asymmetric/example_board_readme.md)
- [KW47-LOC](../../_boards/kw47loc/secure-subsystem_examples/ele_asymmetric/example_board_readme.md)
- [MCXW72-LOC](../../_boards/mcxw72loc/secure-subsystem_examples/ele_asymmetric/example_board_readme.md)
- [FRDM-MCXW72](../../_boards/frdmmcxw72/secure-subsystem_examples/ele_asymmetric/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
