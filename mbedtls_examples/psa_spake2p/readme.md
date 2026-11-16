# psa_spake2p

## Overview

Demonstrates SPAKE2+ (RFC 9383) through the PSA Crypto PAKE API
(`psa_pake_setup`, `psa_pake_output`, `psa_pake_input`,
`psa_pake_get_shared_key`). The PSA core is tf-psa-crypto (mbedTLS 4.x). This
example uses only the standard PSA Crypto API and no device-specific header;
whichever transparent SPAKE2+ driver is enabled in the build (selected in the
board's `prj.conf`) powers itself up through `psa_crypto_init()`. No TLS or
X.509 APIs are used.

Both protocol roles run in the same process and exchange messages through a
pair of byte buffers, in RFC 9383 order:

    prover (client)                          verifier (server)
    ---------------                          -----------------
    shareP   ----------------------------->
                                <----------  shareV
                                <----------  confirmV
    confirmP ----------------------------->

Three configurations are exercised:

| Configuration         | Algorithm                        | Shared secret  |
|-----------------------|----------------------------------|----------------|
| RFC 9383 HMAC-SHA256  | `PSA_ALG_SPAKE2P_HMAC(SHA_256)`  | 32 bytes       |
| RFC 9383 CMAC-AES128  | `PSA_ALG_SPAKE2P_CMAC(SHA_256)`  | 32 bytes       |
| Matter                | `PSA_ALG_SPAKE2P_MATTER`         | 16 bytes       |

The CCC Digital Key variant has no PSA algorithm identifier and cannot be
reached through the PSA PAKE API; use `sgi_pkc_examples/sgi_pkc_spake2p`, which
calls `mcuxClSpake2p` natively, for CCC.

The PSA driver draws fresh ephemeral scalars for every exchange, and there is
no portable, standard PSA API to pin them. So unlike
`sgi_pkc_examples/sgi_pkc_spake2p`, this example cannot reproduce a published test
vector byte-for-bit. Instead each configuration passes when:

- both roles complete key confirmation and derive byte-identical shared
  secrets, and
- two independent runs of the same configuration derive *different* shared
  secrets (showing the ephemeral scalars are not being reused).

An additional run imports a verifier record with a deliberately wrong `w0`
(a mismatched password) and checks that key confirmation is rejected.

## Supported Boards
- [FRDM-MCXA266](../../_boards/frdmmcxa266/mbedtls_examples/psa_spake2p/example_board_readme.md)
- [FRDM-MCXA366](../../_boards/frdmmcxa366/mbedtls_examples/psa_spake2p/example_board_readme.md)
- [FRDM-MCXA577](../../_boards/frdmmcxa577/mbedtls_examples/psa_spake2p/example_board_readme.md)
- [FRDM-MCXA287](../../_boards/frdmmcxa287/mbedtls_examples/psa_spake2p/example_board_readme.md)
- [FRDM-MCXL255](../../_boards/frdmmcxl255/mbedtls_examples/psa_spake2p/cm33/example_board_readme.md)

## Key material

SPAKE2+ registration (deriving `w0`/`w1`/`L` from a password with PBKDF2) is
out of scope for the PSA driver, so this example imports already-derived
records directly. The RFC 9383 Appendix C vector 1 and the Matter CHIP SDK
"Test Set #01" records are used as the password-derived inputs.

- prover record:   `w0 || w1` -- two P-256 scalars (32 + 32 = 64 bytes)
- verifier record: `w0 || L`  -- a scalar plus an uncompressed point (32 + 65 = 97 bytes)

## Build

    west build -p always examples/mbedtls_examples/psa_spake2p \
        --toolchain armgcc --config debug -b frdmmcxa287

## Testing

Every run exercises:

1. RFC 9383 HMAC-SHA256 and CMAC-AES128 exchanges
2. A Matter exchange
3. A second RFC 9383 exchange, checked to differ from the first
4. A rejected exchange using a mismatched password

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
