/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*
 * frdmmcxl255 specific PSA feature trim for mbedtls3x_psatest.
 *
 * Included through MBEDTLS_PSA_CRYPTO_USER_CONFIG_FILE after the example
 * psatest_psa_crypto_config.h. MCXL255 has limited flash, so drop the PSA
 * mechanisms that are not exercised by the psa-arch-tests NXP target
 * configuration (tgt_dev_apis_nxp/nspe/pal_crypto_config.h). Everything the
 * test suite enables (including PBKDF2) is kept.
 */

#ifndef PSATEST_PSA_CRYPTO_USER_CONFIG_H
#define PSATEST_PSA_CRYPTO_USER_CONFIG_H

/* Hash algorithms not tested: MD5, RIPEMD160, SHA-1, SHA-224, SHA3 */
#undef PSA_WANT_ALG_MD5
#undef PSA_WANT_ALG_RIPEMD160
#undef PSA_WANT_ALG_SHA_1
#undef PSA_WANT_ALG_SHA_224
#undef PSA_WANT_ALG_SHA3_224
#undef PSA_WANT_ALG_SHA3_256
#undef PSA_WANT_ALG_SHA3_384
#undef PSA_WANT_ALG_SHA3_512

/* DES and cipher modes not tested */
#undef PSA_WANT_KEY_TYPE_DES
#undef PSA_WANT_ALG_OFB

/* Key exchange / KDF variants not tested */
#undef PSA_WANT_ALG_FFDH
#undef PSA_WANT_KEY_TYPE_DH_KEY_PAIR_BASIC
#undef PSA_WANT_KEY_TYPE_DH_KEY_PAIR_IMPORT
#undef PSA_WANT_KEY_TYPE_DH_KEY_PAIR_EXPORT
#undef PSA_WANT_KEY_TYPE_DH_KEY_PAIR_GENERATE
#undef PSA_WANT_KEY_TYPE_DH_PUBLIC_KEY
#undef PSA_WANT_DH_RFC7919_2048
#undef PSA_WANT_DH_RFC7919_3072
#undef PSA_WANT_DH_RFC7919_4096
#undef PSA_WANT_DH_RFC7919_6144
#undef PSA_WANT_DH_RFC7919_8192
#undef PSA_WANT_ALG_TLS12_ECJPAKE_TO_PMS
#undef PSA_WANT_ALG_JPAKE

/* Elliptic curves not tested (SECP_R1 192/224/256/384 are used and kept) */
#undef PSA_WANT_ECC_BRAINPOOL_P_R1_256
#undef PSA_WANT_ECC_BRAINPOOL_P_R1_384
#undef PSA_WANT_ECC_BRAINPOOL_P_R1_512
#undef PSA_WANT_ECC_MONTGOMERY_255
#undef PSA_WANT_ECC_MONTGOMERY_448
#undef PSA_WANT_ECC_SECP_K1_192
#undef PSA_WANT_ECC_SECP_K1_256
#undef PSA_WANT_ECC_SECP_R1_521

/* Matching legacy curve options, so the curve tables are not linked in */
#undef MBEDTLS_ECP_DP_SECP521R1_ENABLED
#undef MBEDTLS_ECP_DP_SECP192K1_ENABLED
#undef MBEDTLS_ECP_DP_SECP224K1_ENABLED
#undef MBEDTLS_ECP_DP_SECP256K1_ENABLED
#undef MBEDTLS_ECP_DP_BP256R1_ENABLED
#undef MBEDTLS_ECP_DP_BP384R1_ENABLED
#undef MBEDTLS_ECP_DP_BP512R1_ENABLED
#undef MBEDTLS_ECP_DP_CURVE25519_ENABLED
#undef MBEDTLS_ECP_DP_CURVE448_ENABLED

#endif /* PSATEST_PSA_CRYPTO_USER_CONFIG_H */
