/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _TZM_CONFIG_H_
#define _TZM_CONFIG_H_

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */

/* Memory split between the secure and the non-secure application, matching the
 * device linker scripts _ram_s.ld / _ram_ns.ld. Each TCM is 256 KB in four 64 KB
 * TCM gate unit (TGU) blocks: the lower two are secure, the upper two non-secure. */
#define SAU_REGION_NS_ITCM_BASE 0x00020000U /* non-secure code */
#define SAU_REGION_NS_ITCM_END  0x0003FFFFU
#define SAU_REGION_NSC_BASE     0x0001FC00U /* secure gateway veneers */
#define SAU_REGION_NSC_END      0x0001FFFFU
#define SAU_REGION_NS_DTCM_BASE 0x20020000U /* non-secure data, non-secure alias */
#define SAU_REGION_NS_DTCM_END  0x2003FFFFU

/* TGU blocks 2 and 3 of the ITCM and of the DTCM are non-secure */
#define TZM_TGU_NS_BLOCKS 0x0000000CU

/*!
 * @brief Configures the SAU, the TCM gate units and the core security settings.
 */
void BOARD_InitTrustZone(void);

#if defined(__cplusplus)
}
#endif

#endif /* _TZM_CONFIG_H_ */
