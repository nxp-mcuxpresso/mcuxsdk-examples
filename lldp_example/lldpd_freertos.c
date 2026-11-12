/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * examples/lldp_example/lldpd_freertos.c
 *
 * Application entry of the lldpd FreeRTOS example.
 *
 *   main()          board init, OSA_Init(), create the tasks, start the scheduler
 *   lldp_task()     registers the log callback, then lldpd_main() ->
 *                   levent_loop() -> lldp_event_run() -> PAL poll loop
 *                   (never returns)
 *   shell_task()    sets up the lldpcli-like shell, then suspends itself; the
 *                   SDK shell component runs its own task for the command line
 *                   (compiled only when LLDP_SHELL_SUPPORT is 1)
 *   vApplicationStackOverflowHook(), HardFault_Handler()
 *                   diagnostics: print the cause on the debug console, then stop
 *
 * The shell is set up from a task, not from main(): SHELL_Init() prints the
 * prompt with a blocking write that waits with vTaskDelay(), which needs a
 * running scheduler (same structure as the SDK examples with a shell).
 *
 * The shell and LLDP tasks share the lldpd data structures; access is
 * serialised with lldp_pal_lock() (see lldp_event.c).
 */

#include "app.h"
#include "board.h"
#include "fsl_debug_console.h"

#include "FreeRTOS.h"
#include "task.h"

#include "fsl_os_abstraction.h"

#include "daemon/lldpd.h"
#include "log.h"
#include "lldp_pal.h"
#include "lldp_board_config.h"
#include <syslog.h>
#include "lldp_shell.h"


/* Task stacks in 32-bit words.  The LLDP call chain (lldpd -> PAL -> NETC
 * driver -> PRINTF) is deep; check uxTaskGetStackHighWaterMark() before
 * lowering it. */
#define LLDP_TASK_STACK_WORDS   (4096U)  /* 16 KB */
#define LLDP_TASK_PRIORITY      (tskIDLE_PRIORITY + 2U)

/* Shell setup only; the command line itself runs in the SDK shell task. */
#define LLDP_SHELL_INIT_TASK_STACK_WORDS  (512U)   /* 2 KB */
#define LLDP_SHELL_INIT_TASK_PRIORITY     (tskIDLE_PRIORITY + 1U)

/* 1 = start the lldpcli shell, 0 = run lldpd only.  Set by CMakeLists.txt from
 * CONFIG_LLDP_SHELL_SUPPORT (Kconfig / prj.conf). */
#ifndef LLDP_SHELL_SUPPORT
#define LLDP_SHELL_SUPPORT 1
#endif

/*
 * lldpd log messages go to the debug console.  Because a callback is
 * registered, lldpd passes on every message, including the debug ones (the
 * periodic "cleanup all ports" lines, for example).  Debug messages are only
 * shown in a debug build (LLDP_DBG_SUPPORT_VAL in reconfig.cmake).
 */
static void s_log_cb(int severity, const char *msg)
{
#if !LLDP_DBG_SUPPORT
    if (severity >= LOG_DEBUG)
    {
        return;
    }
#else
    (void)severity;
#endif
    PRINTF("[lldpd] %s\r\n", msg);
}

static void lldp_task(void *param)
{
    static char *s_argv[] = {"lldpd", NULL};

    (void)param;
    PRINTF("lldp task started\r\n");

    log_register(s_log_cb);
    log_init(0, 0, "lldpd");

    (void)lldpd_main(1, s_argv, NULL);

    /* lldpd_main() only returns on a fatal error. */
    PRINTF("lldpd stopped\r\n");
    vTaskDelete(NULL);
}

#if LLDP_SHELL_SUPPORT
/*
 * One-shot task: creates the shell (SHELL_Init() starts the SDK shell task and
 * prints the prompt), then suspends itself and is never scheduled again.
 */
static void shell_task(void *param)
{
    (void)param;
    if (lldp_shell_init() != 0)
    {
        PRINTF("shell init failed, running without shell\r\n");
    }
    vTaskSuspend(NULL);
    for (;;)
    {
    }
}
#endif

int main(void)
{
    BOARD_InitHardware();
    OSA_Init(); /* OSA services used by the shell component */
    PRINTF("\r\nlldpd FreeRTOS example\r\n");

    if (xTaskCreate(lldp_task, "lldp", LLDP_TASK_STACK_WORDS, NULL,
                    LLDP_TASK_PRIORITY, NULL) != pdPASS)
    {
        PRINTF("cannot create the LLDP task\r\n");
        for (;;)
        {
        }
    }

#if LLDP_SHELL_SUPPORT
    if (xTaskCreate(shell_task, "shell", LLDP_SHELL_INIT_TASK_STACK_WORDS, NULL,
                    LLDP_SHELL_INIT_TASK_PRIORITY, NULL) != pdPASS)
    {
        PRINTF("cannot create the shell task\r\n");
        for (;;)
        {
        }
    }
#endif

    vTaskStartScheduler();
    for (;;)
    {
    }
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    DbgConsole_Printf("stack overflow in task %s\r\n", pcTaskName);
    for (;;)
    {
    }
}

/*
 * HardFault: print the stacked registers, then stop.  PC is the instruction
 * that faulted, LR the caller; look both up in the .map / objdump.
 */
void HardFault_HandlerC(uint32_t *stack)
{
    DbgConsole_Printf("\r\n*** HardFault ***\r\n");
    DbgConsole_Printf("  PC   = 0x%08lx\r\n", (unsigned long)stack[6]);
    DbgConsole_Printf("  LR   = 0x%08lx\r\n", (unsigned long)stack[5]);
    DbgConsole_Printf("  R0   = 0x%08lx  R1 = 0x%08lx\r\n", (unsigned long)stack[0], (unsigned long)stack[1]);
    DbgConsole_Printf("  CFSR = 0x%08lx  HFSR = 0x%08lx  BFAR = 0x%08lx\r\n",
                      (unsigned long)*(volatile uint32_t *)0xE000ED28UL,
                      (unsigned long)*(volatile uint32_t *)0xE000ED2CUL,
                      (unsigned long)*(volatile uint32_t *)0xE000ED38UL);
    for (;;)
    {
    }
}

/* Pick the stack that was active (MSP in handler mode, PSP in a task). */
__attribute__((naked)) void HardFault_Handler(void)
{
    __asm volatile(
        "tst   lr, #4          \n"
        "ite   eq              \n"
        "mrseq r0, msp         \n"
        "mrsne r0, psp         \n"
        "b     HardFault_HandlerC\n" ::: "r0");
}
