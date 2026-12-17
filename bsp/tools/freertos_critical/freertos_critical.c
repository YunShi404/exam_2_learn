//
// Created by 30547 on 2026/12/17.
//

#include "freertos_critical.h"

// UBaseType_t save_status;
// save_status = freertos_enter_critical();
// freertos_exit_critical(save_status);


static uint8_t freertos_in_isr(void)
{
    uint32_t ipsr;

    __asm__ volatile("MRS %0, ipsr" : "=r"(ipsr));

    return (uint8_t)(ipsr != 0U);
}

UBaseType_t freertos_enter_critical(void)
{
    if (freertos_in_isr())
    {
        return taskENTER_CRITICAL_FROM_ISR();
    }

    taskENTER_CRITICAL();
    return 0;
}

void freertos_exit_critical(UBaseType_t state)
{
    if (freertos_in_isr())
    {
        taskEXIT_CRITICAL_FROM_ISR(state);
    }
    else
    {
        taskEXIT_CRITICAL();
    }
}