/*
 * Copyright 2026 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _PIN_MUX_H_
#define _PIN_MUX_H_

#include "fsl_iomuxc.h"

/***********************************************************************************************************************
 * Definitions
 **********************************************************************************************************************/


/* Symbols to be used with GPIO driver */
#define LPSPI3_DEINITPINS_GPIO_IO08_GPIO_PIN_MASK                     (1U << 8U)   /*!< GPIO pin mask */

/* Symbols to be used with GPIO driver */
#define LPSPI3_DEINITPINS_GPIO_IO09_GPIO_PIN_MASK                     (1U << 9U)   /*!< GPIO pin mask */

/* Symbols to be used with GPIO driver */
#define LPSPI3_DEINITPINS_GPIO_IO10_GPIO_PIN_MASK                    (1U << 10U)   /*!< GPIO pin mask */

/* Symbols to be used with GPIO driver */
#define LPSPI3_DEINITPINS_GPIO_IO11_GPIO_PIN_MASK                    (1U << 11U)   /*!< GPIO pin mask */
/*!
 * @addtogroup pin_mux
 * @{
 */

/***********************************************************************************************************************
 * API
 **********************************************************************************************************************/

#if defined(__cplusplus)
extern "C" {
#endif


/*!
 * @brief Calls initialization functions.
 *
 */
void BOARD_InitBootPins(void);

/*!
 * @brief Configures pin routing and optionally pin electrical features.
 *
 */
void BOARD_InitPins(void);                                 /*!< Function assigned for the core: Cortex-M33[cm33] */

/*!
 * @brief Configures pin routing and optionally pin electrical features.
 *
 */
void LPSPI3_InitPins(void);                                /*!< Function assigned for the core: Cortex-M33[cm33] */

/*!
 * @brief Configures pin routing and optionally pin electrical features.
 *
 */
void LPSPI3_DeinitPins(void);                              /*!< Function assigned for the core: Cortex-M33[cm33] */

#if defined(__cplusplus)
}
#endif

/*!
 * @}
 */
#endif /* _PIN_MUX_H_ */

/***********************************************************************************************************************
 * EOF
 **********************************************************************************************************************/

