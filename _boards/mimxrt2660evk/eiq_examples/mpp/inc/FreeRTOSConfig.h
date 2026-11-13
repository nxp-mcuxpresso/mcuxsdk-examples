/*
 * FreeRTOS Kernel configuration for mimxrt2660evk (Cortex-M85, ARM_CM85_NTZ port).
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * NOTE: this file was previously written against the "classic" FreeRTOS
 * V10.4.3 Cortex-M config style. The kernel actually linked for
 * mimxrt2660evk's cm85_non_trustzone component is FreeRTOS V11.3.1's
 * portable/GCC/ARM_CM85_NTZ/non_secure/port.c. All values below have been
 * cross-checked against the SDK's own Kconfig-generated reference
 * (build/FreeRTOSConfig_Gen.h, produced by building a known-working SDK
 * example - e.g. lvgl_demo_benchmark - for this exact board/port) to make
 * sure every macro that port.c actually reads is present with the correct
 * value, not just "defined to something that compiles".
 */

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#if defined(__ICCARM__) || defined(__CC_ARM) || defined(__GNUC__)
    #include <stdint.h>
    extern uint32_t SystemCoreClock;
#endif

/* check if RTOS_HEAP_SIZE is defined otherwise use default value which is 3MB */
#ifndef RTOS_HEAP_SIZE
#define RTOS_HEAP_SIZE (3 * 1024)
#endif

/*-----------------------------------------------------------
 * Application specific definitions.
 *----------------------------------------------------------*/

#define configUSE_PREEMPTION                    1
#define configUSE_TICKLESS_IDLE                 0
#define configCPU_CLOCK_HZ                      (SystemCoreClock)
#define configTICK_RATE_HZ                      ((TickType_t)1000)
#define configMAX_PRIORITIES                    18
#define configMINIMAL_STACK_SIZE                ((unsigned short)90)
#define configMAX_TASK_NAME_LEN                 20
#define configUSE_16_BIT_TICKS                  0
#define configIDLE_SHOULD_YIELD                 1
#define configUSE_TASK_NOTIFICATIONS            1
/* middleware/flexgpu's vg_lite_finish() blocks on a FreeRTOS task
 * notification at index 1 (TN_HW_OS_EVENT_FINISH, see tn_hw.h/tn_os.c),
 * signalled from the GPU completion ISR. The FreeRTOS default
 * (configTASK_NOTIFICATION_ARRAY_ENTRIES=1) only provides index 0, so that
 * wait can never be satisfied and vg_lite_finish() hangs forever waiting
 * on ulTaskGenericNotifyTake(uxIndexToWaitOn=1, ...). This file is a
 * standalone, hand-written FreeRTOSConfig.h (it does NOT include the
 * Kconfig-generated build/FreeRTOSConfig_Gen.h), so setting
 * CONFIG_configTASK_NOTIFICATION_ARRAY_ENTRIES in prj.conf has no effect
 * here - the value must be set directly in this file. Match the SDK's own
 * working vglite cube_raster_freertos example for this board (value 3). */
#define configTASK_NOTIFICATION_ARRAY_ENTRIES    3

#define configUSE_MUTEXES                       1
#define configUSE_RECURSIVE_MUTEXES             1
#define configUSE_COUNTING_SEMAPHORES           1
#define configUSE_QUEUE_SETS                    1
#define configQUEUE_REGISTRY_SIZE               8
#define configUSE_TIME_SLICING                  1
#define configUSE_NEWLIB_REENTRANT              0
#define configENABLE_BACKWARD_COMPATIBILITY     1
#define configNUM_THREAD_LOCAL_STORAGE_POINTERS 5
#define configSTACK_DEPTH_TYPE                  size_t
#define configMESSAGE_BUFFER_LENGTH_TYPE        size_t

/* Memory allocation related definitions. */
#define configSUPPORT_STATIC_ALLOCATION         0
#define configSUPPORT_DYNAMIC_ALLOCATION        1
#define configTOTAL_HEAP_SIZE                   ((size_t)(RTOS_HEAP_SIZE * 1024))
#define configAPPLICATION_ALLOCATED_HEAP        0

/* Hook function related definitions. */
#define configUSE_IDLE_HOOK                     0
/* 0: flexgpu tn_os.c provides vApplicationTickHook() */
#define configUSE_TICK_HOOK                     0
#define configCHECK_FOR_STACK_OVERFLOW          1


#define configUSE_MALLOC_FAILED_HOOK            1
#define configUSE_DAEMON_TASK_STARTUP_HOOK      0

/* Run time and task stats gathering related definitions. Off unless a test defines
 * configGENERATE_RUN_TIME_STATS=1; the timer is the STM, see src/stm_config.c */
#define configUSE_TRACE_FACILITY                1
#define configUSE_STATS_FORMATTING_FUNCTIONS    1

#if (configGENERATE_RUN_TIME_STATS == 1)
void vConfigureTimerForRunTimeStats(void);
unsigned long vGetTimerForRunTimeStats(void);
#define portCONFIGURE_TIMER_FOR_RUN_TIME_STATS()    vConfigureTimerForRunTimeStats()
#define portGET_RUN_TIME_COUNTER_VALUE()            vGetTimerForRunTimeStats()
#endif


/* Co-routine related definitions. */
#define configUSE_CO_ROUTINES                   0
#define configMAX_CO_ROUTINE_PRIORITIES         2

/* Software timer related definitions. */
#define configUSE_TIMERS                        1
#define configTIMER_TASK_PRIORITY               (configMAX_PRIORITIES - 1)
#define configTIMER_QUEUE_LENGTH                10
#define configTIMER_TASK_STACK_DEPTH            (configMINIMAL_STACK_SIZE * 2)

/* ------------------------------------------------------------------------
 * Cortex-M85 (ARM_CM85_NTZ, FreeRTOS V11.3.1 GCC port) required settings.
 * Values below are taken directly from the SDK's own Kconfig-generated
 * FreeRTOSConfig_Gen.h for this board (built from a known-working example),
 * NOT guessed/derived.
 * ------------------------------------------------------------------------ */
#define configENABLE_MVE                            0
#define configENABLE_FPU                            1
#define configENABLE_MPU                            0
#define configENABLE_TRUSTZONE                      0
/* configRUN_FREERTOS_SECURE_ONLY MUST be 1 here: this is a non-TrustZone
 * (NTZ) build, i.e. FreeRTOS runs entirely on what the port considers the
 * "secure side" (there is no secure/non-secure split at all). Setting this
 * to 0 while configENABLE_TRUSTZONE is also 0 leaves the port in an
 * inconsistent state that the generated reference config never produces. */
#define configRUN_FREERTOS_SECURE_ONLY              1
#define configNUMBER_OF_CORES                       1
#define configUSE_MPU_WRAPPERS_V1                   0
#define configALLOW_UNPRIVILEGED_CRITICAL_SECTIONS  1
/* configCHECK_HANDLER_INSTALLATION=1 enables the assert in
 * xPortStartScheduler() that verifies SVC_Handler/PendSV_Handler are
 * actually installed at vector table indices 11/14. Without this, a broken
 * handler install (startup file's weak stub winning over FreeRTOS's real
 * handler) fails silently: vPortStartFirstTask()'s "svc 0" traps into the
 * wrong handler, the CPU spins forever, and no task ever runs - with no
 * crash or assert to point at it. */
#define configCHECK_HANDLER_INSTALLATION            1
#define configTASK_RETURN_ADDRESS                   (prvTaskExitError)

/* Cortex-M85 interrupt priority settings.
 * The RT2663 silicon implements only 3 NVIC priority bits (confirmed both
 * from __NVIC_PRIO_BITS in MIMXRT2663_COMMON.h and from the SDK's generated
 * configPRIO_BITS for this exact board/port). */
#ifdef __NVIC_PRIO_BITS
#define configPRIO_BITS __NVIC_PRIO_BITS
#else
#define configPRIO_BITS 3
#endif

#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY         ((1U << (configPRIO_BITS)) - 1U)
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY    2
#define configKERNEL_INTERRUPT_PRIORITY \
    (configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
    (configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))
/* configMAX_API_CALL_INTERRUPT_PRIORITY is the modern (V11) name used
 * instead of/alongside configMAX_SYSCALL_INTERRUPT_PRIORITY by newer
 * FreeRTOS ports; both must be defined and consistent. */
#define configMAX_API_CALL_INTERRUPT_PRIORITY \
    (configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))

/* Define to trap errors during development. */
#define configASSERT(x) \
    if ((x) == 0) { taskDISABLE_INTERRUPTS(); for (;;) {} }

/* FreeRTOS MPU specific definitions. */
#define configINCLUDE_APPLICATION_DEFINED_PRIVILEGED_FUNCTIONS 0
#define configTOTAL_MPU_REGIONS                                8
#define configTEX_S_C_B_FLASH                                  0x07UL
#define configTEX_S_C_B_SRAM                                   0x07UL
#define configENFORCE_SYSTEM_CALLS_FROM_KERNEL_ONLY            1

/* Optional functions. */
#define INCLUDE_vTaskPrioritySet                1
#define INCLUDE_uxTaskPriorityGet               1
#define INCLUDE_vTaskDelete                     1
#define INCLUDE_vTaskSuspend                    1
#define INCLUDE_xResumeFromISR                  1
#define INCLUDE_vTaskDelayUntil                 1
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_xTaskGetSchedulerState          1
#define INCLUDE_xTaskGetCurrentTaskHandle       1
#define INCLUDE_uxTaskGetStackHighWaterMark     0
#define INCLUDE_xTaskGetIdleTaskHandle          0
#define INCLUDE_eTaskGetState                   0
#define INCLUDE_xEventGroupSetBitFromISR        1
#define INCLUDE_xTimerPendFunctionCall          0
#define INCLUDE_xTaskAbortDelay                 0
#define INCLUDE_xTaskGetHandle                  0
#define INCLUDE_xTaskResumeFromISR              1

/* Map FreeRTOS port interrupt handlers to CMSIS IRQ names. */
#define vPortSVCHandler     SVC_Handler
#define xPortPendSVHandler  PendSV_Handler
#define xPortSysTickHandler SysTick_Handler

#endif /* FREERTOS_CONFIG_H */
