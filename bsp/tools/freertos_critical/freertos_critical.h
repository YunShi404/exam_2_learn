//
// Created by 30547 on 2026/12/17.
//

#ifndef EXAM_2_LEARN_FREERTOS_CRITICAL_H
#define EXAM_2_LEARN_FREERTOS_CRITICAL_H

#include "FreeRTOS.h"
#include "task.h"

UBaseType_t freertos_enter_critical(void);
void freertos_exit_critical(UBaseType_t state);

#endif //EXAM_2_LEARN_FREERTOS_CRITICAL_H