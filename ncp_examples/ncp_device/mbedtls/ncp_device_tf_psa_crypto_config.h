/*
 * Copyright The Mbed TLS Contributors
 * SPDX-License-Identifier: Apache-2.0
 * Copyright 2017, 2021-2026 NXP. Not a Contribution
 *
 * Licensed under the Apache License, Version 2.0 (the "License"); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*
 * ncp_device_tf_psa_crypto_config.h
 *
 * PSA crypto layer configuration for ncp_device.
 * Loaded as part of TF_PSA_CRYPTO_CONFIG_FILE (must be in the PSA crypto
 * layer; do NOT load via MBEDTLS_USER_CONFIG_FILE as PSA_WANT_* macros must
 * be in place before crypto_adjust_config_enable_builtins.h runs).
 *
 * This file contains:
 *   - Crypto infrastructure module enables (CTR_DRBG, HMAC_DRBG, NIST_KW,
 *     MD, PK, PEM, ASN1, PKCS5, PSA_CRYPTO)
 *   - Software performance tuning (MPI/ECP window sizes)
 *   - Guards for removed/ local copies (MBEDTLS_DES_C, DHM_C, ECDH_C)
 *   - PSA_WANT_* capability declarations (algorithms, ECC curves, key types)
 *
 * Modules that are auto-enabled by PSA_WANT_* via
 * crypto_adjust_config_enable_builtins.h must NOT be listed here:
 * MBEDTLS_AES_C, MBEDTLS_CCM_C, MBEDTLS_GCM_C, MBEDTLS_CMAC_C,
 * MBEDTLS_ECDSA_C, MBEDTLS_SHA256_C, MBEDTLS_RSA_C, MBEDTLS_CIPHER_C, etc.
 *
 * NOTE: this file is intentionally near-identical to
 * examples/ncp_examples/ncp_host/mbedtls/ncp_host_tf_psa_crypto_config.h.
 * ncp_device and ncp_host each need their own TF_PSA_CRYPTO_USER_CONFIG_FILE
 * and must not share one (coupling their mbedtls/PSA config would make
 * future changes risk breaking an unrelated component). If you change
 */

#ifndef NCP_DEVICE_TF_PSA_CRYPTO_CONFIG_H
#define NCP_DEVICE_TF_PSA_CRYPTO_CONFIG_H

/* --- Platform / FreeRTOS (must be in PSA user config for mbedtls 4.x) --- */

#include "fsl_device_registers.h"
#include "fsl_debug_console.h"
#if (defined(USE_RTOS) && (USE_RTOS > 0U)) && defined(SDK_OS_FREE_RTOS)
#include "FreeRTOS.h"

void *pvPortCalloc(size_t num, size_t size);

#define MBEDTLS_PLATFORM_MEMORY
#define MBEDTLS_PLATFORM_STD_CALLOC pvPortCalloc
#define MBEDTLS_PLATFORM_STD_FREE   vPortFree
#endif /* USE_RTOS && SDK_OS_FREE_RTOS */

#define MBEDTLS_PLATFORM_PRINTF_MACRO PRINTF

/* --- Crypto infrastructure modules --- */

#define MBEDTLS_PLATFORM_C
#define MBEDTLS_CTR_DRBG_C
#define MBEDTLS_HMAC_DRBG_C
/* MBEDTLS_ENTROPY_C was removed in TF-PSA-Crypto 1.0 (entropy is now internal) */
#define MBEDTLS_NIST_KW_C
#define MBEDTLS_MD_C
#define MBEDTLS_BASE64_C
#define MBEDTLS_PEM_PARSE_C
#define MBEDTLS_PEM_WRITE_C
#define MBEDTLS_PK_C
#define MBEDTLS_PK_PARSE_C
#define MBEDTLS_PK_WRITE_C
#define MBEDTLS_ASN1_PARSE_C
#define MBEDTLS_ASN1_WRITE_C
#define MBEDTLS_PKCS5_C
#define MBEDTLS_PSA_CRYPTO_C
#define MBEDTLS_AESNI_C
#define MBEDTLS_SELF_TEST
#define MBEDTLS_PK_PARSE_EC_EXTENDED

/* --- Software performance tuning (reduce peak RAM usage) --- */

#define MBEDTLS_MPI_WINDOW_SIZE         1    /* max MPI window size */
#define MBEDTLS_ECP_WINDOW_SIZE         2    /* max ECP window size */
#define MBEDTLS_MPI_MAX_SIZE          512    /* max bytes for usable MPIs */
#define MBEDTLS_ECP_FIXED_POINT_OPTIM   1    /* reduce peak memory usage */
#define MBEDTLS_AES_ROM_TABLES               /* store AES tables in ROM */
#define MBEDTLS_ECP_NIST_OPTIM               /* NIST curve optimizations */

/*
 * mbedtls 4.x: enable private member access for legacy API compatibility.
 *
 * Must be defined in the config file (before any mbedtls header is included
 * via build_info.h) so that private_access.h sees it on its very first
 * inclusion.  The local removed/ module headers guard their public API
 * behind this macro.
 */
#define MBEDTLS_ALLOW_PRIVATE_ACCESS


/* --- PSA_WANT_* capability declarations --- */
/*
 * PSA_WANT_ALG_JPAKE is intentionally omitted: ncp_device does not use
 * JPAKE. The SDK base config (mcux_mbedtls_psa_crypto_config.h) may define
 * it; coex_mbedtls_psa_crypto_config.h issues a #undef to disable it.
 */
#define PSA_WANT_ALG_CBC_NO_PADDING             1
#define PSA_WANT_ALG_CBC_PKCS7                  1
#define PSA_WANT_ALG_CCM                        1
#define PSA_WANT_ALG_CMAC                       1
#define PSA_WANT_ALG_CFB                        1
#define PSA_WANT_ALG_CTR                        1
#define PSA_WANT_ALG_DETERMINISTIC_ECDSA        1
#define PSA_WANT_ALG_ECB_NO_PADDING             1
#define PSA_WANT_ALG_ECDH                       1
#define PSA_WANT_ALG_ECDSA                      1
/* PSA_WANT_ALG_ECDSA_ANY is not a valid config option in TF-PSA-Crypto 1.0 */
#define PSA_WANT_ALG_GCM                        1
#define PSA_WANT_ALG_HKDF                       1
#define PSA_WANT_ALG_HKDF_EXTRACT               1
#define PSA_WANT_ALG_HKDF_EXPAND                1
#define PSA_WANT_ALG_HMAC                       1
#define PSA_WANT_ALG_MD5                        1
#define PSA_WANT_ALG_OFB                        1
#define PSA_WANT_ALG_PBKDF2_HMAC                1
#define PSA_WANT_ALG_RSA_OAEP                   1
#define PSA_WANT_ALG_RSA_PKCS1V15_CRYPT         1
#define PSA_WANT_ALG_RSA_PKCS1V15_SIGN          1
/* PSA_WANT_ALG_RSA_PKCS1V15_SIGN_RAW is not a valid config option in TF-PSA-Crypto 1.0 */
#define PSA_WANT_ALG_RSA_PSS                    1
#define PSA_WANT_ALG_SHA_1                      1
#define PSA_WANT_ALG_SHA_224                    1
#define PSA_WANT_ALG_SHA_256                    1
#define PSA_WANT_ALG_SHA_384                    1
#define PSA_WANT_ALG_SHA_512                    1
#define PSA_WANT_ALG_TLS12_PRF                  1
#define PSA_WANT_ALG_TLS12_PSK_TO_MS            1

/* mbedtls 4.x dropped all curves with key size <= 224 bits (secp192r1,
 * secp224r1, secp192k1, secp224k1). PSA_WANT_ECC_SECP_R1_192 in particular
 * triggers a hard #error in tf_psa_crypto_check_config.h. Only 256-bit and
 * larger curves are listed here. */
#define PSA_WANT_ECC_MONTGOMERY_255             1
#define PSA_WANT_ECC_MONTGOMERY_448             1
#define PSA_WANT_ECC_SECP_K1_256                1
#define PSA_WANT_ECC_SECP_R1_256                1
#define PSA_WANT_ECC_SECP_R1_384                1
#define PSA_WANT_ECC_SECP_R1_521                1
#define PSA_WANT_ECC_BRAINPOOL_P_R1_256         1
#define PSA_WANT_ECC_BRAINPOOL_P_R1_384         1
#define PSA_WANT_ECC_BRAINPOOL_P_R1_512         1

#define PSA_WANT_KEY_TYPE_DERIVE                1
#define PSA_WANT_KEY_TYPE_HMAC                  1
#define PSA_WANT_KEY_TYPE_AES                   1
#define PSA_WANT_KEY_TYPE_ECC_PUBLIC_KEY        1
#define PSA_WANT_KEY_TYPE_RAW_DATA              1
#define PSA_WANT_KEY_TYPE_RSA_PUBLIC_KEY        1
#define PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_BASIC    1
#define PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_IMPORT   1
#define PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_EXPORT   1
#define PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_GENERATE 1
#define PSA_WANT_KEY_TYPE_ECC_KEY_PAIR_DERIVE   1
#define PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_BASIC    1
#define PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_IMPORT   1
#define PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_EXPORT   1
#define PSA_WANT_KEY_TYPE_RSA_KEY_PAIR_GENERATE 1

#endif /* NCP_DEVICE_TF_PSA_CRYPTO_CONFIG_H */

