/* -------------------------------------------------------------------------- */
/*                             Copyright 2025 NXP                             */
/*                    SPDX-License-Identifier: BSD-3-Clause                   */
/* -------------------------------------------------------------------------- */

#ifndef _PIN_MUX_LP_H_
#define _PIN_MUX_LP_H_

/*!
 * @addtogroup FWK_Pinmux_module
 * @{
 */
/*!
 * @addtogroup FWK_Pinmux_LP
 * The FWK_Pinmux_LP module
 *
 * FWK_Pinmux_LP module provides APIs to manage wakeup source muxing.
 * @{
 */

/* -------------------------------------------------------------------------- */
/*                                  Includes                                  */
/* -------------------------------------------------------------------------- */

#include "fsl_pm_device.h"

/* -------------------------------------------------------------------------- */
/*                                Public macros                               */
/* -------------------------------------------------------------------------- */

/*!
 * \brief Defines the wake up source for the button0
 *        Can be an external pin or an internal module mapped to WUU
 *        Based on supported wake up sources from SDK power manager (see fsl_pm_device.h)
 *        Button0 (SW1) is mapped to PTC1 on KW43-LOC board
 *
 */
#define BOARD_WAKEUP_SOURCE_BUTTON0 (uint32_t) PM_WSID_PTC1_FALLING_EDGE

/*!
 * \brief Defines the wake up source for the button1
 *        Can be an external pin or an internal module mapped to WUU
 *        Based on supported wake up sources from SDK power manager (see fsl_pm_device.h)
 *        Button1 (SW2) is mapped to PTC7 on KW43-LOC board
 *
 */
#define BOARD_WAKEUP_SOURCE_BUTTON1 (uint32_t) PM_WSID_PTC7_FALLING_EDGE

/*!
 * @}  end of FWK_Pinmux_LP addtogroup
 */
/*!
 * @}  end of FWK_Pinmux_module addtogroup
 */

#endif /* _BOARD_LP_H_ */