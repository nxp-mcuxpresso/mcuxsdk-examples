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
 * ncp_host_mbedtls_config.h
 *
 * TLS/X.509 layer configuration for ncp_host.
 * Used as MBEDTLS_USER_CONFIG_FILE (loaded after MBEDTLS_CONFIG_FILE via
 * mbedtls/build_info.h).
 *
 * Contains only macros that belong to the TLS/X.509 layer and are still
 * valid in mbedtls 4.x. PSA_WANT_* and crypto infrastructure macros live
 * in the companion file ncp_host_tf_psa_crypto_config.h.
 *
 * Based on wpa_supp_mbedtls_config.h from wpa_supplicant-rtos.
 */

#ifndef NCP_HOST_MBEDTLS_CONFIG_H
#define NCP_HOST_MBEDTLS_CONFIG_H

/************************* SSL buffer sizes ***********************************/

/* MBEDTLS_SSL_MAX_CONTENT_LEN was removed in mbedtls 4.x. */
#define MBEDTLS_SSL_IN_CONTENT_LEN  (1024 * 8)
#define MBEDTLS_SSL_OUT_CONTENT_LEN (1024 * 8)

/************************* SSL feature flags **********************************/

#define MBEDTLS_SSL_ALL_ALERT_MESSAGES
#define MBEDTLS_SSL_CONTEXT_SERIALIZATION
#define MBEDTLS_SSL_ENCRYPT_THEN_MAC
#define MBEDTLS_SSL_EXTENDED_MASTER_SECRET
#define MBEDTLS_SSL_KEEP_PEER_CERTIFICATE
#define MBEDTLS_SSL_RENEGOTIATION
#define MBEDTLS_SSL_MAX_FRAGMENT_LENGTH
#define MBEDTLS_SSL_PROTO_TLS1_2
#define MBEDTLS_SSL_PROTO_TLS1_3
#define MBEDTLS_SSL_TLS1_3_KEY_EXCHANGE_MODE_PSK_ENABLED
#define MBEDTLS_SSL_TLS1_3_KEY_EXCHANGE_MODE_EPHEMERAL_ENABLED
#define MBEDTLS_SSL_TLS1_3_KEY_EXCHANGE_MODE_PSK_EPHEMERAL_ENABLED
#define MBEDTLS_SSL_PROTO_DTLS
#define MBEDTLS_SSL_ALPN
#define MBEDTLS_SSL_DTLS_ANTI_REPLAY
#define MBEDTLS_SSL_DTLS_HELLO_VERIFY
#define MBEDTLS_SSL_DTLS_CLIENT_PORT_REUSE
#define MBEDTLS_SSL_SESSION_TICKETS
#define MBEDTLS_SSL_SERVER_NAME_INDICATION

/************************* Key exchange ***************************************/

#define MBEDTLS_KEY_EXCHANGE_PSK_ENABLED
#define MBEDTLS_KEY_EXCHANGE_ECDHE_PSK_ENABLED
#define MBEDTLS_KEY_EXCHANGE_ECDHE_RSA_ENABLED
#define MBEDTLS_KEY_EXCHANGE_ECDHE_ECDSA_ENABLED

/************************* X.509 **********************************************/

#define MBEDTLS_X509_RSASSA_PSS_SUPPORT
#define MBEDTLS_X509_USE_C
#define MBEDTLS_X509_CRT_PARSE_C
#define MBEDTLS_X509_CRL_PARSE_C
#define MBEDTLS_X509_CSR_PARSE_C
#define MBEDTLS_X509_CREATE_C
#define MBEDTLS_X509_CRT_WRITE_C
#define MBEDTLS_X509_CSR_WRITE_C

/************************* TLS module enables *********************************/

#define MBEDTLS_SSL_TLS_C
#define MBEDTLS_SSL_CLI_C
#define MBEDTLS_SSL_SRV_C
#define MBEDTLS_SSL_CACHE_C
#define MBEDTLS_SSL_COOKIE_C
#define MBEDTLS_SSL_TICKET_C

/************************* Error / version ************************************/

/*
 * MBEDTLS_ERROR_C enables mbedtls_strerror() which translates error codes
 * to human-readable strings.  The implementation lives in error.c, a
 * generated file that the SDK mbedtls 4.x build does not yet ship.
 * Disable for now; use mbedtls_high_level_strerr() as fallback.
 *
 * MBEDTLS_ERROR_STRERROR_DUMMY provides a stub mbedtls_strerror() when
 * MBEDTLS_ERROR_C is disabled; also requires error.c, so disable too.
 *
 * #undef is needed because mcux_mbedtls_config.h (MBEDTLS_CONFIG_FILE)
 * defines both macros before this user config file is loaded.
 */
#undef MBEDTLS_ERROR_C
#undef MBEDTLS_ERROR_STRERROR_DUMMY
#define MBEDTLS_VERSION_C

#endif /* NCP_HOST_MBEDTLS_CONFIG_H */
