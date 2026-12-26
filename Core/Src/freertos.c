/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "FreeRTOS.h"
#include "cmsis_os2.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "attitude.h"
#include "motor.h"
#include "freertos_uart.h"
#include "imu.h"
#include "pid.h"
#include "remote.h"
#include "bsp_usb_cdc.h"
#include <stdio.h>
#include <string.h>
#include "led.h"
#include "buzzer.h"
#include "remote.h"
#include "attitude.h"
#include "can.h"
#include "fdb_def.h"
#include "flashdb.h"
#include "W25Q64_Flash.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
double motor_pid_output;
/* USER CODE END Variables */
/* Definitions for motor */
osThreadId_t motorHandle;
const osThreadAttr_t motor_attributes = {
  .name = "motor",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for debug */
osThreadId_t debugHandle;
const osThreadAttr_t debug_attributes = {
  .name = "debug",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityLow,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void motortask(void *argument);
void debugtask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of motor */
  motorHandle = osThreadNew(motortask, NULL, &motor_attributes);

  /* creation of debug */
  debugHandle = osThreadNew(debugtask, NULL, &debug_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_motortask */
/**
  * @brief  Function implementing the motor thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_motortask */
void motortask(void *argument)
{
  /* USER CODE BEGIN motortask */
  remote_data_type remote_data;
  Motor_struct motor_back;
  PID_member motor_pid;
  Motor_register(GM6020_1, FDCAN_1, GM6020_1234_I);
  PID_Init(&motor_pid, 6, 15, 0, 400, 6000);
  uint32_t last_tick = osKernelGetTickCount();
  uint32_t now_tick = osKernelGetTickCount();
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
    Get_Remote_data(&remote_data);
    Motor_get_motor_status(GM6020_1, &motor_back);
    now_tick = osKernelGetTickCount();
    if (remote_data.sw1 == 1 && remote_data.sw2 == 1 && remote_data.online == 1 && motor_back.status == 1)
    {
      float dt = (now_tick - last_tick) * 0.001f;
      motor_pid_output = PID(&motor_pid, remote_data.ch3 / 3.0f, motor_back.speed, dt);
      Motor_writein(GM6020_1, motor_pid_output);
    }
    else
    {
      PID_Reset(&motor_pid);
      motor_pid_output = 0;
      Motor_writein(GM6020_1, 0);
    }
    Motor_send(GM6020_1234_I);
    last_tick = now_tick;
  }
  /* USER CODE END motortask */
}

/* USER CODE BEGIN Header_debugtask */
/**
* @brief Function implementing the debug thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_debugtask */
void debugtask(void *argument)
{
  /* USER CODE BEGIN debugtask */
  int16_t can_status;
  Motor_struct motor_status;
  remote_data_type remote_status;
  /* Infinite loop */
  for(;;)
  {
    CAN_get_status(FDCAN_1, &can_status);
    if (can_status == -10)    LED(0,0,200);
    Motor_get_motor_status(GM6020_1, &motor_status);
    if (motor_status.status == -1)    LED(200,0,0);
    if (motor_status.status == -2)    LED(0,0,200);
    Get_Remote_data(&remote_status);
    if (remote_status.status == -4)    LED(0,200,0);
    UART_printf_Transmit(UART_1, "%d,%d,%d,%f,%d,%f,%d,%d\n", can_status, remote_status.status, motor_status.status, motor_pid_output, motor_status.speed, remote_status.ch3 / 5.0f, remote_status.sw1, remote_status.sw2);
    osDelay(100);
  }
  /* USER CODE END debugtask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

