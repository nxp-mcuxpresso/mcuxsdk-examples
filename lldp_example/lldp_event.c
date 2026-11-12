/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * examples/lldp_example/lldp_event.c
 *
 * FreeRTOS implementation of the OS hooks of the lldpd PAL
 * (middleware/lldpd/freertos/module/lldp_pal/lldp_pal.h).  This is the only
 * place where the PAL touches the RTOS.
 *
 *   lldp_pal_tick_ms()   millisecond time base for all PAL deadlines
 *   lldp_pal_yield_ms()  sleep between two poll-loop iterations
 *   lldp_pal_lock()/_unlock()
 *                        lldpd is not thread safe.  The LLDP task (poll loop)
 *                        and the shell task both use lldpd data, so both take
 *                        this recursive mutex.
 *
 * It also holds the two FreeRTOS callbacks for static idle / timer task
 * memory, required because prj.conf sets
 * CONFIG_configSUPPORT_STATIC_ALLOCATION.
 */

#include "lldp_pal.h"

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"
#include "timers.h"

static SemaphoreHandle_t s_mutex;
static StaticSemaphore_t s_mutex_storage;

uint32_t lldp_pal_tick_ms(void)
{
    return (uint32_t)(((uint64_t)xTaskGetTickCount() * 1000U) / configTICK_RATE_HZ);
}

void lldp_pal_yield_ms(uint32_t ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms));
}

/* The mutex is created on first use (static storage, no heap).  The first
 * call comes from the LLDP task before any other task uses lldpd data, and the
 * critical section keeps the creation safe anyway. */
void lldp_pal_lock(void)
{
    if (s_mutex == NULL)
    {
        taskENTER_CRITICAL();
        if (s_mutex == NULL)
        {
            s_mutex = xSemaphoreCreateRecursiveMutexStatic(&s_mutex_storage);
        }
        taskEXIT_CRITICAL();
    }
    (void)xSemaphoreTakeRecursive(s_mutex, portMAX_DELAY);
}

void lldp_pal_unlock(void)
{
    (void)xSemaphoreGiveRecursive(s_mutex);
}

/*
 * Static memory for the idle and timer tasks.  Required by FreeRTOS because
 * prj.conf enables CONFIG_configSUPPORT_STATIC_ALLOCATION.
 */
void vApplicationGetIdleTaskMemory(StaticTask_t **ppxIdleTaskTCBBuffer,
                                   StackType_t  **ppxIdleTaskStackBuffer,
                                   size_t        *pulIdleTaskStackSize)
{
    static StaticTask_t s_idle_tcb;
    static StackType_t  s_idle_stack[configMINIMAL_STACK_SIZE];

    *ppxIdleTaskTCBBuffer   = &s_idle_tcb;
    *ppxIdleTaskStackBuffer = s_idle_stack;
    *pulIdleTaskStackSize   = configMINIMAL_STACK_SIZE;
}

void vApplicationGetTimerTaskMemory(StaticTask_t **ppxTimerTaskTCBBuffer,
                                    StackType_t  **ppxTimerTaskStackBuffer,
                                    size_t        *pulTimerTaskStackSize)
{
    static StaticTask_t s_timer_tcb;
    static StackType_t  s_timer_stack[configTIMER_TASK_STACK_DEPTH];

    *ppxTimerTaskTCBBuffer   = &s_timer_tcb;
    *ppxTimerTaskStackBuffer = s_timer_stack;
    *pulTimerTaskStackSize   = configTIMER_TASK_STACK_DEPTH;
}

