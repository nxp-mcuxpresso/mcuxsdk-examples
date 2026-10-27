/*
 * Copyright 2026 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _SGI_PKC_SPAKE2P_H_
#define _SGI_PKC_SPAKE2P_H_

#include "sgi_pkc_spake2p.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/
#define EXIT_CODE_ERROR 0x00U
#define EXIT_CODE_OK    0x01U
/*******************************************************************************
 * API
 ******************************************************************************/
#if defined(MCUXCL_FEATURE_SPAKE2P_VARIANT_MATTER)
extern bool mcuxClSpake2p_Matter_P256_example(void);
extern bool mcuxClSpake2p_Draft02_P256_example(void);
#endif
#if defined(MCUXCL_FEATURE_SPAKE2P_VARIANT_CCC)
extern bool mcuxClSpake2p_CCC_P256_example(void);
#endif
#if defined(MCUXCL_FEATURE_SPAKE2P_VARIANT_RFC9383)
extern bool mcuxClSpake2p_Rfc9383_P256_example(void);
extern bool mcuxClSpake2p_KeySchedule_test(void);
#endif

#endif /* _SGI_PKC_SPAKE2P_H_ */
