/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*
 * SPAKE2+ through the PSA Crypto PAKE API.
 *
 * This example exercises the psa_pake_* driver for SPAKE2+ end to end, using
 * only the standard PSA Crypto API (tf-psa-crypto); no TLS or X.509 APIs are
 * called, and no device-specific header is included. Whichever transparent
 * SPAKE2+ driver is enabled in the build (see the board's prj.conf) powers
 * itself up through psa_crypto_init(); this file does not know or care which
 * one that is.
 *
 * Both protocol roles are driven in-process, so the "network" is just a pair
 * of byte buffers. Per RFC 9383 the prover is the PSA client and the verifier
 * is the PSA server, and the message flow is
 *
 *     prover                                   verifier
 *     ------                                   --------
 *     shareP  ------------------------------->
 *                                 <----------  shareV
 *                                 <----------  confirmV
 *     confirmP ------------------------------>
 *
 * which is exactly the ordering the PSA core enforces
 * (psa_check_spake2p_sequence).
 *
 * The ephemeral scalars are drawn fresh by the driver for every exchange, so
 * unlike sgi_pkc_examples/sgi_pkc_spake2p this example cannot reproduce a
 * published test vector bit-for-bit through the PSA API alone (there is no
 * portable, standard way to pin a PSA driver's internal RNG). Instead this
 * checks the properties that make the protocol self-consistent: the prover
 * and verifier password-derived records (w0/w1/L) still come from the
 * published RFC 9383 and Matter vectors, both sides must derive the *same*
 * shared secret, two independent runs must derive *different* secrets, and a
 * mismatched password must fail key confirmation.
 */

#include "app.h"
#include "board.h"
#include "fsl_debug_console.h"

#include <psa/crypto.h>
#include "psa/crypto_extra.h"

#include <stdbool.h>
#include <string.h>

/*******************************************************************************
 * Test vectors
 ******************************************************************************/

/* ---------------------------------------------------------------------------
 * RFC 9383 Appendix C, vector 1: P256-SHA256-HKDF-SHA256-HMAC-SHA256.
 *
 * The registration phase (turning a password into w0/w1/L via PBKDF2 and a
 * scalar reduction) is out of scope for the SPAKE2+ driver, so the derived
 * values are supplied directly, which is also how a real device would ship
 * them.
 *
 * Prover record:   w0 || w1     (two P-256 scalars, 32 + 32 bytes)
 * Verifier record: w0 || L      (a scalar plus an uncompressed point, 32 + 65)
 * ------------------------------------------------------------------------- */

#define SPAKE2P_W0 \
    0xbbu, 0x8eu, 0x1bu, 0xbcu, 0xf3u, 0xc4u, 0x8fu, 0x62u, 0xc0u, 0x8du, 0xb2u, 0x43u, \
    0x65u, 0x2au, 0xe5u, 0x5du, 0x3eu, 0x55u, 0x86u, 0x05u, 0x3fu, 0xcau, 0x77u, 0x10u, \
    0x29u, 0x94u, 0xf2u, 0x3au, 0xd9u, 0x54u, 0x91u, 0xb3u

static const uint8_t rfc9383_prover_record[64] = {
    /* w0 */
    SPAKE2P_W0,
    /* w1 */
    0x7eu, 0x94u, 0x5fu, 0x34u, 0xd7u, 0x87u, 0x85u, 0xb8u, 0xa3u, 0xefu, 0x44u, 0xd0u,
    0xdfu, 0x5au, 0x1au, 0x97u, 0xd6u, 0xb3u, 0xb4u, 0x60u, 0x40u, 0x9au, 0x34u, 0x5cu,
    0xa7u, 0x83u, 0x03u, 0x87u, 0xa7u, 0x4bu, 0x1du, 0xbau,
};

static const uint8_t rfc9383_verifier_record[97] = {
    /* w0 -- must match the prover's w0 */
    SPAKE2P_W0,
    /* L = w1 * P, an uncompressed P-256 point (0x04 || X || Y) */
    0x04u, 0xebu, 0x7cu, 0x9du, 0xb3u, 0xd9u, 0xa9u, 0xebu, 0x1fu, 0x8au, 0xdau, 0xb8u,
    0x1bu, 0x57u, 0x94u, 0xc1u, 0xf1u, 0x3au, 0xe3u, 0xe2u, 0x25u, 0xefu, 0xbeu, 0x91u,
    0xeau, 0x48u, 0x74u, 0x25u, 0x85u, 0x4cu, 0x7fu, 0xc0u, 0x0fu, 0x00u, 0xbfu, 0xedu,
    0xcbu, 0xd0u, 0x9bu, 0x24u, 0x00u, 0x14u, 0x2du, 0x40u, 0xa1u, 0x4fu, 0x20u, 0x64u,
    0xefu, 0x31u, 0xdfu, 0xaau, 0x90u, 0x3bu, 0x91u, 0xd1u, 0xfau, 0xeau, 0x70u, 0x93u,
    0xd8u, 0x35u, 0x96u, 0x6eu, 0xfdu,
};

/* A verifier record a real device would see if the user typed the wrong
 * password: same L (so the key type / point decode still succeeds) but a
 * w0 that no longer matches the prover's. Key confirmation must fail. */
static const uint8_t rfc9383_verifier_record_wrong_w0[97] = {
    /* w0, deliberately different from SPAKE2P_W0 */
    0x11u, 0x22u, 0x33u, 0x44u, 0x55u, 0x66u, 0x77u, 0x88u, 0x99u, 0xaau, 0xbbu, 0xccu,
    0xddu, 0xeeu, 0xffu, 0x00u, 0x11u, 0x22u, 0x33u, 0x44u, 0x55u, 0x66u, 0x77u, 0x88u,
    0x99u, 0xaau, 0xbbu, 0xccu, 0xddu, 0xeeu, 0xffu, 0x00u,
    /* L, unchanged */
    0x04u, 0xebu, 0x7cu, 0x9du, 0xb3u, 0xd9u, 0xa9u, 0xebu, 0x1fu, 0x8au, 0xdau, 0xb8u,
    0x1bu, 0x57u, 0x94u, 0xc1u, 0xf1u, 0x3au, 0xe3u, 0xe2u, 0x25u, 0xefu, 0xbeu, 0x91u,
    0xeau, 0x48u, 0x74u, 0x25u, 0x85u, 0x4cu, 0x7fu, 0xc0u, 0x0fu, 0x00u, 0xbfu, 0xedu,
    0xcbu, 0xd0u, 0x9bu, 0x24u, 0x00u, 0x14u, 0x2du, 0x40u, 0xa1u, 0x4fu, 0x20u, 0x64u,
    0xefu, 0x31u, 0xdfu, 0xaau, 0x90u, 0x3bu, 0x91u, 0xd1u, 0xfau, 0xeau, 0x70u, 0x93u,
    0xd8u, 0x35u, 0x96u, 0x6eu, 0xfdu,
};

/* "SPAKE2+-P256-SHA256-HKDF-SHA256-HMAC-SHA256 Test Vectors" (56 bytes) */
static const uint8_t rfc9383_context[] =
    "SPAKE2+-P256-SHA256-HKDF-SHA256-HMAC-SHA256 Test Vectors";

static const uint8_t prover_id[]   = "client";
static const uint8_t verifier_id[] = "server";

/* ---------------------------------------------------------------------------
 * Matter: CHIP SDK "Test Set #01" (TestPASESession.cpp), PinCode = 20202021,
 * Salt = "SPAKE2P Key Salt", IterationCount = 1000.
 *
 * Only w0 and L are published by the CHIP SDK; w1 was independently
 * re-derived and confirmed to reproduce L (= w1 * P) bit-for-bit. Matter
 * mandates empty identities.
 * ------------------------------------------------------------------------- */

#define MATTER_W0 \
    0xB9u, 0x61u, 0x70u, 0xAAu, 0xE8u, 0x03u, 0x34u, 0x68u, \
    0x84u, 0x72u, 0x4Fu, 0xE9u, 0xA3u, 0xB2u, 0x87u, 0xC3u, \
    0x03u, 0x30u, 0xC2u, 0xA6u, 0x60u, 0x37u, 0x5Du, 0x17u, \
    0xBBu, 0x20u, 0x5Au, 0x8Cu, 0xF1u, 0xAEu, 0xCBu, 0x35u

static const uint8_t matter_prover_record[64] = {
    /* w0 */
    MATTER_W0,
    /* w1 */
    0x82u, 0x3Du, 0x26u, 0x42u, 0x25u, 0xE3u, 0x6Fu, 0x49u,
    0x23u, 0xB4u, 0x3Au, 0xD6u, 0x4Fu, 0x8Cu, 0x86u, 0x2Au,
    0x30u, 0xF4u, 0xA1u, 0x29u, 0xBBu, 0xF9u, 0xEEu, 0x80u,
    0x74u, 0xA3u, 0x2Du, 0x6Du, 0x67u, 0x58u, 0x6Au, 0x90u,
};

static const uint8_t matter_verifier_record[97] = {
    /* w0 */
    MATTER_W0,
    /* L = w1 * P */
    0x04u, 0x57u, 0xF8u, 0xABu, 0x79u, 0xEEu, 0x25u, 0x3Au,
    0xB6u, 0xA8u, 0xE4u, 0x6Bu, 0xB0u, 0x9Eu, 0x54u, 0x3Au,
    0xE4u, 0x22u, 0x73u, 0x6Du, 0xE5u, 0x01u, 0xE3u, 0xDBu,
    0x37u, 0xD4u, 0x41u, 0xFEu, 0x34u, 0x49u, 0x20u, 0xD0u,
    0x95u, 0x48u, 0xE4u, 0xC1u, 0x82u, 0x40u, 0x63u, 0x0Cu,
    0x4Fu, 0xF4u, 0x91u, 0x3Cu, 0x53u, 0x51u, 0x38u, 0x39u,
    0xB7u, 0xC0u, 0x7Fu, 0xCCu, 0x06u, 0x27u, 0xA1u, 0xB8u,
    0x57u, 0x3Au, 0x14u, 0x9Fu, 0xCDu, 0x1Fu, 0xA4u, 0x66u,
    0xCFu,
};

/* "CHIP PAKE V1 Commissioning" (26 ASCII bytes). psa_pake_set_context expects
 * the already-hashed Context for PSA_ALG_SPAKE2P_MATTER ([MATTER] section
 * 3.10.3: Context := Hash(ContextPrefixValue || PBKDFParamRequest ||
 * PBKDFParamResponse)); the driver does not hash it internally. The caller
 * hashes it below with psa_hash_compute before calling psa_pake_set_context.
 * In a real commissioning flow this prefix is followed by the serialized
 * PBKDFParamRequest/Response TLV before being hashed; this example hashes
 * only the fixed prefix, matching the degenerate empty-messages case
 * ([MATTER] section 3.10.3: "in case ... messages are not exchanged, they
 * SHALL be replaced by empty strings"). */
static const uint8_t matter_context_prefix[] = "CHIP PAKE V1 Commissioning";

/*******************************************************************************
 * Helpers
 ******************************************************************************/

#define CHECK(expr)                                                            \
    do {                                                                       \
        psa_status_t _s = (expr);                                              \
        if (_s != PSA_SUCCESS) {                                               \
            PRINTF("\t%s failed: %d\r\n", #expr, (int)_s);                     \
            goto cleanup;                                                      \
        }                                                                      \
    } while (0)

static psa_status_t import_record(psa_key_type_t type, psa_algorithm_t alg,
                                  const uint8_t *data, size_t data_length,
                                  mbedtls_svc_key_id_t *key)
{
    psa_key_attributes_t attr = PSA_KEY_ATTRIBUTES_INIT;
    psa_set_key_type(&attr, type);
    psa_set_key_algorithm(&attr, alg);
    psa_set_key_usage_flags(&attr, PSA_KEY_USAGE_DERIVE);
    return psa_import_key(&attr, data, data_length, key);
}

/*******************************************************************************
 * One full exchange
 ******************************************************************************/

/*! @brief One full SPAKE2+ exchange between a prover and a verifier.
 *
 * @param name           Label for the console log.
 * @param alg            PSA SPAKE2+ algorithm identifier.
 * @param prover_record  w0 || w1, 64 bytes.
 * @param verifier_rec   w0 || L, 97 bytes.
 * @param context        Protocol context, passed to psa_pake_set_context as-is
 *                       (for Matter, the caller must already have hashed it;
 *                       see matter_context_prefix above).
 * @param context_len    Length of @p context in bytes.
 * @param use_identities Bind explicit identities; must be false for Matter.
 * @param expect_confirm_fail
 *                       When true, this run is expected to fail key
 *                       confirmation (e.g. a mismatched password); any
 *                       failure up to and including the confirmation step
 *                       counts as success, and no shared secret is produced.
 * @param out_secret     Optional, receives the derived secret.
 * @param out_secret_len Optional, receives its length.
 *
 * @return true if the exchange behaved as expected (matching secrets for a
 *         normal run, or a confirmation failure when @p expect_confirm_fail
 *         is set).
 */
static bool run_exchange(const char *name, psa_algorithm_t alg,
                         const uint8_t *prover_record,
                         const uint8_t *verifier_rec,
                         const uint8_t *context, size_t context_len,
                         bool use_identities,
                         bool expect_confirm_fail,
                         uint8_t *out_secret, size_t *out_secret_len)
{
    bool ok = false;
    psa_pake_operation_t prover   = PSA_PAKE_OPERATION_INIT;
    psa_pake_operation_t verifier = PSA_PAKE_OPERATION_INIT;
    mbedtls_svc_key_id_t prover_key   = MBEDTLS_SVC_KEY_ID_INIT;
    mbedtls_svc_key_id_t verifier_key = MBEDTLS_SVC_KEY_ID_INIT;
    mbedtls_svc_key_id_t secret_p_key = MBEDTLS_SVC_KEY_ID_INIT;
    mbedtls_svc_key_id_t secret_v_key = MBEDTLS_SVC_KEY_ID_INIT;

    /* Largest message is the 65-byte uncompressed key share. */
    uint8_t share_p[PSA_PAKE_OUTPUT_MAX_SIZE];
    uint8_t share_v[PSA_PAKE_OUTPUT_MAX_SIZE];
    uint8_t confirm_p[PSA_PAKE_OUTPUT_MAX_SIZE];
    uint8_t confirm_v[PSA_PAKE_OUTPUT_MAX_SIZE];
    size_t share_p_len = 0, share_v_len = 0;
    size_t confirm_p_len = 0, confirm_v_len = 0;

    uint8_t secret_p[64], secret_v[64];
    size_t secret_p_len = 0, secret_v_len = 0;

    PRINTF("%s:\r\n", name);

    psa_pake_cipher_suite_t suite = PSA_PAKE_CIPHER_SUITE_INIT;
    psa_pake_cs_set_algorithm(&suite, alg);
    psa_pake_cs_set_primitive(&suite,
        PSA_PAKE_PRIMITIVE(PSA_PAKE_PRIMITIVE_TYPE_ECC,
                           PSA_ECC_FAMILY_SECP_R1, 256));
    /* SPAKE2+ always performs explicit key confirmation, and the pake_ext
     * driver (components/psa_crypto_driver/pake_ext/) requires
     * CONFIRMED_KEY for it. */
    psa_pake_cs_set_key_confirmation(&suite, PSA_PAKE_CONFIRMED_KEY);

    CHECK(import_record(PSA_KEY_TYPE_SPAKE2P_KEY_PAIR(PSA_ECC_FAMILY_SECP_R1),
                        alg, prover_record, 64u, &prover_key));
    CHECK(import_record(PSA_KEY_TYPE_SPAKE2P_PUBLIC_KEY(PSA_ECC_FAMILY_SECP_R1),
                        alg, verifier_rec, 97u, &verifier_key));

    CHECK(psa_pake_setup(&prover, prover_key, &suite));
    CHECK(psa_pake_setup(&verifier, verifier_key, &suite));

    CHECK(psa_pake_set_role(&prover, PSA_PAKE_ROLE_CLIENT));
    CHECK(psa_pake_set_role(&verifier, PSA_PAKE_ROLE_SERVER));

    /* The protocol context binds the transcript. Both sides must use the same
     * value; it is passed to psa_pake_set_context verbatim for every
     * algorithm here. For Matter, @p context is already the caller-computed
     * SHA-256 digest (see matter_context_prefix above); RFC9383 uses its raw,
     * unhashed context directly. */
    CHECK(psa_pake_set_context(&prover, context, context_len));
    CHECK(psa_pake_set_context(&verifier, context, context_len));

    if (use_identities) {
        /* Identity binding: each side must name itself and its peer
         * consistently, otherwise key confirmation will fail. Matter fixes both
         * identities to the empty string and so must skip this. */
        CHECK(psa_pake_set_user(&prover, prover_id, sizeof(prover_id) - 1));
        CHECK(psa_pake_set_peer(&prover, verifier_id, sizeof(verifier_id) - 1));
        CHECK(psa_pake_set_user(&verifier, verifier_id, sizeof(verifier_id) - 1));
        CHECK(psa_pake_set_peer(&verifier, prover_id, sizeof(prover_id) - 1));
    }

    /* prover -> verifier: shareP */
    CHECK(psa_pake_output(&prover, PSA_PAKE_STEP_KEY_SHARE,
                          share_p, sizeof(share_p), &share_p_len));
    CHECK(psa_pake_input(&verifier, PSA_PAKE_STEP_KEY_SHARE,
                         share_p, share_p_len));

    /* verifier -> prover: shareV, then confirmV */
    CHECK(psa_pake_output(&verifier, PSA_PAKE_STEP_KEY_SHARE,
                          share_v, sizeof(share_v), &share_v_len));
    CHECK(psa_pake_input(&prover, PSA_PAKE_STEP_KEY_SHARE,
                         share_v, share_v_len));

    CHECK(psa_pake_output(&verifier, PSA_PAKE_STEP_CONFIRM,
                          confirm_v, sizeof(confirm_v), &confirm_v_len));

    if (expect_confirm_fail) {
        /* A mismatched password still produces well-formed shares (the curve
         * points are valid), but the prover's confirmV check must now fail:
         * each side computed a different K_main from a different Z/V. */
        psa_status_t confirm_status =
            psa_pake_input(&prover, PSA_PAKE_STEP_CONFIRM, confirm_v, confirm_v_len);
        if (confirm_status == PSA_SUCCESS) {
            PRINTF("\tconfirmation unexpectedly succeeded with a wrong password\r\n");
            goto cleanup;
        }
        ok = true;
        PRINTF("\tsuccess! (confirmation rejected: %d)\r\n", (int)confirm_status);
        goto cleanup;
    }

    CHECK(psa_pake_input(&prover, PSA_PAKE_STEP_CONFIRM,
                         confirm_v, confirm_v_len));

    /* prover -> verifier: confirmP */
    CHECK(psa_pake_output(&prover, PSA_PAKE_STEP_CONFIRM,
                          confirm_p, sizeof(confirm_p), &confirm_p_len));
    CHECK(psa_pake_input(&verifier, PSA_PAKE_STEP_CONFIRM,
                         confirm_p, confirm_p_len));

    /* psa_pake_get_shared_key outputs a *key object*, not raw bytes, so the
     * secret is imported into a key slot and then exported to compare the two
     * sides. A real application would normally keep it opaque and feed it
     * straight into a KDF. */
    psa_key_attributes_t secret_attr = PSA_KEY_ATTRIBUTES_INIT;
    psa_set_key_type(&secret_attr, PSA_KEY_TYPE_DERIVE);
    psa_set_key_usage_flags(&secret_attr,
                            PSA_KEY_USAGE_DERIVE | PSA_KEY_USAGE_EXPORT);
    psa_set_key_algorithm(&secret_attr, PSA_ALG_HKDF(PSA_ALG_SHA_256));

    CHECK(psa_pake_get_shared_key(&prover, &secret_attr, &secret_p_key));
    CHECK(psa_pake_get_shared_key(&verifier, &secret_attr, &secret_v_key));

    CHECK(psa_export_key(secret_p_key, secret_p, sizeof(secret_p),
                         &secret_p_len));
    CHECK(psa_export_key(secret_v_key, secret_v, sizeof(secret_v),
                         &secret_v_len));

    if (secret_p_len != secret_v_len || secret_p_len == 0u) {
        PRINTF("\tshared secret length mismatch: %u vs %u\r\n",
               (unsigned)secret_p_len, (unsigned)secret_v_len);
        goto cleanup;
    }
    if (memcmp(secret_p, secret_v, secret_p_len) != 0) {
        PRINTF("\tshared secrets differ\r\n");
        goto cleanup;
    }

    if (out_secret != NULL && out_secret_len != NULL) {
        memcpy(out_secret, secret_p, secret_p_len);
        *out_secret_len = secret_p_len;
    }

    ok = true;
    PRINTF("\tsuccess!\r\n");

cleanup:
    /* Abort is idempotent and safe on a never-set-up operation, so it runs on
     * every path. */
    (void)psa_pake_abort(&prover);
    (void)psa_pake_abort(&verifier);
    (void)psa_destroy_key(prover_key);
    (void)psa_destroy_key(verifier_key);
    (void)psa_destroy_key(secret_p_key);
    (void)psa_destroy_key(secret_v_key);

    /* Never leave a negotiated secret on the stack. */
    memset(secret_p, 0, sizeof(secret_p));
    memset(secret_v, 0, sizeof(secret_v));

    return ok;
}

/*******************************************************************************
 * Main
 ******************************************************************************/

int main(void)
{
    BOARD_InitHardware();

    PRINTF(" * PSA SPAKE2+ example * \r\n\r\n");

    PRINTF("psa_crypto_init:\r\n");
    psa_status_t status = psa_crypto_init();
    if (status != PSA_SUCCESS) {
        PRINTF("\tpsa_crypto_init failed: %d\r\n", (int)status);
        goto exit;
    }
    PRINTF("\tsuccess!\r\n");

    /* Each exchange below draws fresh ephemeral scalars from whichever RNG
     * the enabled driver uses internally; there is no portable PSA-level way
     * to pin them, so these checks are agreement-based rather than
     * byte-exact. The RFC 9383 Appendix C vector 1 and the Matter CHIP SDK
     * "Test Set #01" password-derived records (w0/w1/L) are still the
     * published ones; see sgi_pkc_examples/sgi_pkc_spake2p for the byte-exact
     * test-vector checks against the pinned scalars. */
    uint8_t run1[64], run2[64];
    size_t  run1_len = 0u, run2_len = 0u;

    (void)run_exchange("RFC9383 HMAC-SHA256 exchange",
                       PSA_ALG_SPAKE2P_HMAC(PSA_ALG_SHA_256),
                       rfc9383_prover_record, rfc9383_verifier_record,
                       rfc9383_context, sizeof(rfc9383_context) - 1u, true,
                       false, run1, &run1_len);

    (void)run_exchange("RFC9383 CMAC-AES128 exchange",
                       PSA_ALG_SPAKE2P_CMAC(PSA_ALG_SHA_256),
                       rfc9383_prover_record, rfc9383_verifier_record,
                       rfc9383_context, sizeof(rfc9383_context) - 1u, true,
                       false, NULL, NULL);

    /* Matter derives a 16-byte secret and mandates empty identities. The
     * context passed to psa_pake_set_context must already be hashed; see
     * matter_context_prefix above. */
    uint8_t matter_context[32];
    size_t  matter_context_len = 0u;
    (void)psa_hash_compute(PSA_ALG_SHA_256, matter_context_prefix,
                           sizeof(matter_context_prefix) - 1u,
                           matter_context, sizeof(matter_context),
                           &matter_context_len);
    (void)run_exchange("Matter exchange",
                       PSA_ALG_SPAKE2P_MATTER,
                       matter_prover_record, matter_verifier_record,
                       matter_context, matter_context_len, false,
                       false, NULL, NULL);

    (void)run_exchange("RFC9383 HMAC-SHA256, second run",
                       PSA_ALG_SPAKE2P_HMAC(PSA_ALG_SHA_256),
                       rfc9383_prover_record, rfc9383_verifier_record,
                       rfc9383_context, sizeof(rfc9383_context) - 1u, true,
                       false, run2, &run2_len);

    PRINTF("Two runs derive different secrets:\r\n");
    if (run1_len != 0u && run1_len == run2_len &&
        memcmp(run1, run2, run1_len) != 0) {
        PRINTF("\tsuccess!\r\n");
    } else {
        PRINTF("\tephemeral scalar reuse suspected\r\n");
    }

    (void)run_exchange("Wrong password is rejected",
                       PSA_ALG_SPAKE2P_HMAC(PSA_ALG_SHA_256),
                       rfc9383_prover_record, rfc9383_verifier_record_wrong_w0,
                       rfc9383_context, sizeof(rfc9383_context) - 1u, true,
                       true, NULL, NULL);

exit:
    mbedtls_psa_crypto_free();

    PRINTF("\r\n * Example End * \r\n\r\n");

    while (1) {
        GETCHAR();
    }
}
