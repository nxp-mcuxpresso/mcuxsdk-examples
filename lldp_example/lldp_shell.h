/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * examples/lldp_example/lldp_shell.h
 *
 * lldpcli-like shell of the FreeRTOS example (see lldp_shell.c for the command
 * list).  Compiled only when CONFIG_LLDP_SHELL_SUPPORT=y.
 */

#ifndef LLDP_SHELL_H_
#define LLDP_SHELL_H_

#ifdef __cplusplus
extern "C" {
#endif

/*!
 * @brief Register the lldpcli commands with the SDK shell component.
 *
 * Call from a task (see shell_task() in lldpd_freertos.c): SHELL_Init() prints
 * the first prompt with a blocking write that waits with vTaskDelay(), which
 * needs a running scheduler.
 * @return 0 on success, -1 if the scheduler is not running or the shell could
 *         not be created.
 */
int lldp_shell_init(void);

#ifdef __cplusplus
}
#endif

#endif /* LLDP_SHELL_H_ */
