# els_pkc_asymmetric

## Overview
The ELS PKC application provides examples which demonstrate usage of asymmetric cryptography algorithms with the ELS PKC crypto library:
- ECC NIST P-256 key generation, signing and verification (ELS)
- ECDSA NIST P-384 deterministic signature generation (PKC, RFC 6979 test vector) - only on devices with deterministic ECDSA support (e.g. i.MX RT700)
- RSA signing without encoding and verification without verification step (PKC)
- RSA-PSS signing and verification with SHA-256 (PKC)
- ECC Curve25519 key agreement (PKC)
- TLS master key and session keys derivation (ELS)

## Running the demo
The log below shows the output of the demo in the terminal window (example from i.MX RT700, other devices do not run the P-384 test):
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
ELS PKC asymmetric cipher example

============================
ELS ECC P-256 keygen sign verify:pass
PKC ECDSA P-384 sign:pass
PKC RSA no-verify:pass
PKC RSA sign no-encode:pass
PKC RSA-PSS sign SHA256:pass
PKC RSA-PSS verify SHA256:pass
PKC ECC Curve25519:pass
TLS Master session keys:pass

============================
RESULT: All 8 test PASS!!
ELS example END
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

## Supported Boards
- [FRDM-MCXN236](../../_boards/frdmmcxn236/els_pkc_examples/els_pkc_asymmetric/example_board_readme.md)
- [FRDM-MCXN947](../../_boards/frdmmcxn947/els_pkc_examples/els_pkc_asymmetric/example_board_readme.md)
- [FRDM-MCXN947T](../../_boards/frdmmcxn947t/els_pkc_examples/els_pkc_asymmetric/example_board_readme.md)
- [FRDM-RW612](../../_boards/frdmrw612/els_pkc_examples/els_pkc_asymmetric/example_board_readme.md)
- [FRDM-RW610FML](../../_boards/frdmrw610fml/els_pkc_examples/els_pkc_asymmetric/example_board_readme.md)
- [LPCXpresso55S36](../../_boards/lpcxpresso55s36/els_pkc_examples/els_pkc_asymmetric/example_board_readme.md)
- [MCX-N5XX-EVK](../../_boards/mcxn5xxevk/els_pkc_examples/els_pkc_asymmetric/example_board_readme.md)
- [MCX-N9XX-EVK](../../_boards/mcxn9xxevk/els_pkc_examples/els_pkc_asymmetric/example_board_readme.md)
- [MIMXRT700-EVK](../../_boards/mimxrt700evk/els_pkc_examples/els_pkc_asymmetric/example_board_readme.md)
- [FRDM-IMXRT700](../../_boards/frdmimxrt700/els_pkc_examples/els_pkc_asymmetric/example_board_readme.md)
- [RD-RW612-BGA](../../_boards/rdrw612bga/els_pkc_examples/els_pkc_asymmetric/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
