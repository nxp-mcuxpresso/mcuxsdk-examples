# psa_crypto_mldsa

## Overview

PSA Crypto example to demonstrate ML-DSA operations. It showcases key generation,
key imports, exports, message signing and signature verification.

## Supported Boards
- [FRDM-MCXA577](../../_boards/frdmmcxa577/mbedtls_examples/psa_crypto_mldsa/example_board_readme.md)
- [FRDM-MCXA266](../../_boards/frdmmcxa266/mbedtls_examples/psa_crypto_mldsa/example_board_readme.md)
- [FRDM-MCXA287](../../_boards/frdmmcxa287/mbedtls_examples/psa_crypto_mldsa/example_board_readme.md)
- [FRDM-MCXA366](../../_boards/frdmmcxa366/mbedtls_examples/psa_crypto_mldsa/example_board_readme.md)
- [FRDM-MCXL255](../../_boards/frdmmcxl255/mbedtls_examples/psa_crypto_mldsa/cm33/example_board_readme.md)
- [FRDM-KW43](../../_boards/frdmkw43/mbedtls_examples/psa_crypto_mldsa/example_board_readme.md)
- [KW43-LOC](../../_boards/kw43loc/mbedtls_examples/psa_crypto_mldsa/example_board_readme.md)
- [FRDM-MCXW70](../../_boards/frdmmcxw70/mbedtls_examples/psa_crypto_mldsa/example_board_readme.md)
- [MCXW70-LOC](../../_boards/mcxw70loc/mbedtls_examples/psa_crypto_mldsa/example_board_readme.md)

## Running the demo
The log below shows the output of the example in the terminal window:
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
 * PSA ML-DSA example *

******** ML-DSA-44 ********
Call psa_import_key() OK
Call psa_sign_message() OK
Call psa_verify_message() OK
Call psa_export_key() OK
Key pair matches original seed value OK
Call psa_export_public_key() OK
Public key matches expected value OK
Call psa_destroy_key() OK
******** ML-DSA-44 (Public Key) ********
Call psa_import_key() with key pair OK
Call psa_sign_message() with key pair OK
Call psa_export_public_key() with key pair OK
Call psa_destroy_key() with key pair OK
Call psa_import_key() with public key OK
Call psa_verify_message() with public key OK
Call psa_export_public_key() with public key OK
Public key matches expected value OK
Call psa_destroy_key() with public key OK
******** ML-DSA-44 (Invalid Key Pair Size) ********
Call psa_import_key() with too large key pair size OK
******** ML-DSA-65 ********
Call psa_generate_key() OK
Call psa_sign_message() OK
Call psa_verify_message() OK
Call psa_destroy_key() OK
******** ML-DSA-65 (Invalid Signature) ********
Call psa_generate_key() OK
Call psa_sign_message() OK
Call psa_verify_message() on invalid signature OK
Call psa_destroy_key() OK
******** ML-DSA-87 ********
Call psa_generate_key() OK
Call psa_sign_message() OK
Call psa_verify_message() OK
Call psa_destroy_key() OK
******** ML-DSA-87 (Small Signature Buffer Size) ********
Call psa_generate_key() OK
Call psa_sign_message() with small output signature buffer OK
Call psa_destroy_key() OK

 * Example End *
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
