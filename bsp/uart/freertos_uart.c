//
// Created by 30547 on 2026/11/15.
//
#include "freertos.h"
#include "freertos_uart.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "main.h"
#include "led.h"
#include "buzzer.h"
#include <stdarg.h>
#include "task.h"
#include "freertos_critical.h"
int8_t uart_error = 0;
static Device Device_List[Device_num + 1];//这里加1是为了让数组能从一开始，0那个就不要了，为了能和串口id对上（串口从1开始而数组从0开始）
int16_t uart_record[1024] = {0};
uint32_t uart_record_tick[1024] = {0};
uint8_t uart_record_id[1024] = {0};
uint16_t uart_record_head = 0;
uint8_t uart_error_count[Device_num + 1] = {0};

static void UART_record_error(UART_ID id, int16_t error)
{
    UBaseType_t save_status = freertos_enter_critical();
    if (error != -5)
    {
        if (id >= 1 && id <= Device_num)
            uart_error_count[id]++;
        else
            uart_error_count[0]++;
        uart_record_head++;
        if (uart_record_head >= 1024)
            uart_record_head = 0;

        uart_record_tick[uart_record_head] = HAL_GetTick();
        uart_record[uart_record_head] = error;
        if (id >= 1 && id <= Device_num)
        {
            uart_record_id[uart_record_head] = id;
        }
        else
        {
            uart_record_id[uart_record_head] = 0;
        }
    }
    freertos_exit_critical(save_status);


}

//初始化函数：注册串口
void UART_Init(UART_ID id, UART_HandleTypeDef *huart, p_data_process data_process_x)
{

    Device_List[id].huart = huart;
    Device_List[id].TX_DMA_busy = 0;
    Device_List[id].TX_BUF_head = 0;
    Device_List[id].TX_BUF_tail = 0;
    Device_List[id].rx_buffer_use = 0;
    // Device_List[id].process_flag = 0;
    Device_List[id].data_process = data_process_x;
    Device_List[id].uart_tx_lost = 0;
    Device_List[id].uart_rx_lost = 0;
    Device_List[id].status = 1;

    // 清除启动前已经挂起的串口错误
    __HAL_UART_CLEAR_FLAG(
        huart,
        UART_CLEAR_PEF |
        UART_CLEAR_FEF |
        UART_CLEAR_NEF |
        UART_CLEAR_OREF
    );

    // 清掉 HAL 保存的软件错误状态
    huart->ErrorCode = HAL_UART_ERROR_NONE;

    HAL_UARTEx_ReceiveToIdle_DMA(huart, Device_List[id].rx_buffer[Device_List[id].rx_buffer_use], rx_buffer_size);
}


int UART_DMA_Transmit(UART_ID id, uint8_t *data, uint32_t size)
{
    if (size == 0 || id < 1 || id > 10 || data == NULL || Device_List[id].huart == NULL ) //错误指示aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa
    {
        UBaseType_t save_status;

        save_status = freertos_enter_critical();
        UART_record_error(id, -101);
        uart_error = -101;
        freertos_exit_critical(save_status);
        return -1;
    }

    UBaseType_t save_status;

    save_status = freertos_enter_critical();
    uint16_t used = (Device_List[id].TX_BUF_head >= Device_List[id].TX_BUF_tail) ? (Device_List[id].TX_BUF_head - Device_List[id].TX_BUF_tail) : (TX_BUF_SIZE - Device_List[id].TX_BUF_tail + Device_List[id].TX_BUF_head);
    uint16_t free_space = TX_BUF_SIZE - used - 1;

    if (free_space < size) //错误指示aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa
    {
        Device_List[id].status = -1;
        UART_record_error(id, -1);
        freertos_exit_critical(save_status);
        return -2;
    }
    for (uint16_t i = 0; i < size; i++)
    {
        Device_List[id].TX_BUF[Device_List[id].TX_BUF_head] = data[i];
        Device_List[id].TX_BUF_head = (Device_List[id].TX_BUF_head + 1) % TX_BUF_SIZE;
    }
    uint16_t len = 0;
    if (!Device_List[id].TX_DMA_busy)
    {
        Device_List[id].TX_DMA_busy = 1;
        while (Device_List[id].TX_BUF_tail != Device_List[id].TX_BUF_head && len < TX_Middle_BUF_SIZE)
        {
            Device_List[id].TX_Middle_BUF[len++] = Device_List[id].TX_BUF[Device_List[id].TX_BUF_tail];
            Device_List[id].TX_BUF_tail = (Device_List[id].TX_BUF_tail + 1) % TX_BUF_SIZE;
        }
        freertos_exit_critical(save_status);
        HAL_StatusTypeDef back;
        back = HAL_UART_Transmit_DMA(Device_List[id].huart, Device_List[id].TX_Middle_BUF, len);
        if (back != HAL_OK )
        {
            Device_List[id].uart_tx_lost++;
            if (Device_List[id].TX_BUF_tail >= len)//尾指针回退
            {
                Device_List[id].TX_BUF_tail -= len;
            }
            else
            {
                Device_List[id].TX_BUF_tail =
                    TX_BUF_SIZE - (len - Device_List[id].TX_BUF_tail);
            }
            Device_List[id].TX_DMA_busy = 0;
            if (back == HAL_ERROR)        Device_List[id].status = -2;
            if (back == HAL_BUSY)        Device_List[id].status = -3;
            if (back == HAL_TIMEOUT)        Device_List[id].status = -4;
            UBaseType_t record_save_status;

            record_save_status = freertos_enter_critical();
            UART_record_error(id, Device_List[id].status);
            freertos_exit_critical(record_save_status);
            return -3;
        }
        else
        {
            Device_List[id].status = 1;
            uart_error = 0;
            return 1;
        }

    }
    else
    {
        Device_List[id].status = -5;
        UART_record_error(id, -5);
        freertos_exit_critical(save_status);
        return -4;
    }
}


void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    UART_ID id = Device_num + 1;
    for (uint8_t i = 1; i < Device_num + 1; i++)
    {
        if (Device_List[i].huart == huart)
        {
            id = (UART_ID)i;
            break;
        }
    }

    if (id == Device_num + 1)         //错误指示aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa
    {
        UBaseType_t record_save_status;
        record_save_status = freertos_enter_critical();
        uart_error = -102;
        UART_record_error((UART_ID)0, -102);
        freertos_exit_critical(record_save_status);
        return;
    }

    uint16_t len = 0;
    UBaseType_t save_status;
    save_status = freertos_enter_critical();
    while (Device_List[id].TX_BUF_tail != Device_List[id].TX_BUF_head && len < TX_Middle_BUF_SIZE)
    {
        Device_List[id].TX_Middle_BUF[len++] = Device_List[id].TX_BUF[Device_List[id].TX_BUF_tail];
        Device_List[id].TX_BUF_tail = (Device_List[id].TX_BUF_tail + 1) % TX_BUF_SIZE;
    }
    if (len == 0)
    {
        Device_List[id].TX_DMA_busy = 0;
        freertos_exit_critical(save_status);
    }
    else
    {
        freertos_exit_critical(save_status);
        HAL_StatusTypeDef back;
        back = HAL_UART_Transmit_DMA(Device_List[id].huart, Device_List[id].TX_Middle_BUF, len);
        if (back != HAL_OK )
        {
            if (Device_List[id].TX_BUF_tail >= len)//尾指针回退
            {
                Device_List[id].TX_BUF_tail -= len;
            }
            else
            {
                Device_List[id].TX_BUF_tail =
                    TX_BUF_SIZE - (len - Device_List[id].TX_BUF_tail);
            }
            Device_List[id].TX_DMA_busy = 0;
            if (back == HAL_ERROR)        Device_List[id].status = -6;
            if (back == HAL_BUSY)        Device_List[id].status = -7;
            if (back == HAL_TIMEOUT)        Device_List[id].status = -8;
            Device_List[id].uart_tx_lost += 1;
            UBaseType_t record_save_status;
            record_save_status = freertos_enter_critical();
            UART_record_error(id, Device_List[id].status);
            freertos_exit_critical(record_save_status);
        }
    }
}

int UART_printf_Transmit(UART_ID id, const char* format, ...)
{
    if (id < 1 || id > Device_num || Device_List[id].huart == NULL || format == NULL) //错误指示aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa
    {
        UBaseType_t save_status;

        save_status = freertos_enter_critical();
        uart_error = -103;
        UART_record_error(id, -103);
        freertos_exit_critical(save_status);
        return -5;
    }
    char buffer[128];//这里是裸机的一半，因为任务栈大小默认是512，256太多了
    va_list arg;
    va_start(arg, format);
    int len = vsnprintf(buffer,sizeof(buffer), format, arg);
    va_end(arg);
    if (len > 0)
    {
        if (len < sizeof(buffer))
        {
            int back = UART_DMA_Transmit(id, (uint8_t *)buffer, (uint16_t)len);
            return back;
        }
        else
        {
            UBaseType_t save_status;

            save_status = freertos_enter_critical();
            Device_List[id].status = -9;
            UART_record_error(id, -9);
            freertos_exit_critical(save_status);
            return -6;
        }
    }
    else
    {
        UBaseType_t save_status;

        save_status = freertos_enter_critical();
        uart_error = -104;
        UART_record_error(id, -104);
        freertos_exit_critical(save_status);
        return -7;
    }
}



void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef* huart, uint16_t size)
{
    UART_ID id = Device_num + 1;
    for (uint8_t i = 1; i < Device_num + 1; i++)
    {
        if (Device_List[i].huart == huart)
        {
            id = (UART_ID)i;
            break;
        }
    }

    if (id == Device_num + 1)         //错误指示aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa
    {
        UBaseType_t record_save_status;
        record_save_status = freertos_enter_critical();
        uart_error = -105;
        UART_record_error((UART_ID)0, -105);
        freertos_exit_critical(record_save_status);
        return;
    }
    HAL_StatusTypeDef back;
    back = HAL_UARTEx_ReceiveToIdle_DMA(huart, Device_List[id].rx_buffer[Device_List[id].rx_buffer_use ^ 1], rx_buffer_size);
    Device_List[id].len = size;
    if (Device_List[id].data_process != NULL)
    {
        Device_List[id].data_process(Device_List[id].rx_buffer[Device_List[id].rx_buffer_use], Device_List[id].len);
    }
    Device_List[id].rx_buffer_use = Device_List[id].rx_buffer_use ^ 1;
    if (back == HAL_OK )
    {
        Device_List[id].status = 2;
        uart_error = 0;
    }
    else
    {
        Device_List[id].uart_rx_lost++;
        if (back == HAL_ERROR)          Device_List[id].status = -15;
        if (back == HAL_BUSY)           Device_List[id].status = -16;
        if (back == HAL_TIMEOUT)        Device_List[id].status = -17;
        UART_record_error(id, Device_List[id].status);
    }

}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    UART_ID id = Device_num + 1;

    for (uint8_t i = 1; i < Device_num + 1; i++)
    {
        if (Device_List[i].huart == huart)
        {
            id = (UART_ID)i;
            break;
        }
    }

    if (id == Device_num + 1)
    {
        UBaseType_t record_save_status;
        record_save_status = freertos_enter_critical();
        uart_error = -106;
        UART_record_error((UART_ID)0, -106);
        freertos_exit_critical(record_save_status);
        return;
    }

    uint32_t hal_uart_error = huart->ErrorCode;

    /*
     * 串口硬件错误状态：
     * PE = -10，FE = -11，NE = -12，ORE = -13，DMA = -14。
     * ErrorCode 可能同时包含多个错误位，后写入的状态表示更严重的错误。
     */
    UBaseType_t record_save_status;
    record_save_status = freertos_enter_critical();
    if ((hal_uart_error & HAL_UART_ERROR_PE) != 0U)
    {
        Device_List[id].status = -10;
        UART_record_error(id, -10);
    }
    if ((hal_uart_error & HAL_UART_ERROR_FE) != 0U)
    {
        Device_List[id].status = -11;
        UART_record_error(id, -11);
    }
    if ((hal_uart_error & HAL_UART_ERROR_NE) != 0U)
    {
        Device_List[id].status = -12;
        UART_record_error(id, -12);
    }
    if ((hal_uart_error & HAL_UART_ERROR_ORE) != 0U)
    {
        Device_List[id].status = -13;
        UART_record_error(id, -13);
    }
    if ((hal_uart_error & HAL_UART_ERROR_DMA) != 0U)
    {
        Device_List[id].status = -14;
        UART_record_error(id, -14);
    }
    freertos_exit_critical(record_save_status);

    /*
     * 任意 DMA 错误都可能已经中止发送 DMA，因此必须先恢复发送端状态。
     * 若接收 DMA 仍在工作，也不能让后面的提前返回跳过这一步。
     */
    if ((hal_uart_error & HAL_UART_ERROR_DMA) != 0U)
    {
        UBaseType_t save_status;
        save_status = freertos_enter_critical();
        Device_List[id].TX_DMA_busy = 0;
        freertos_exit_critical(save_status);
    }

    /*
     * 非阻塞接收错误时 DMA 仍在工作，不能重复启动；
     * 只有 HAL 已将接收状态恢复为 READY 时才重新启动。
     */
    if (huart->RxState != HAL_UART_STATE_READY)
    {
        huart->ErrorCode = HAL_UART_ERROR_NONE;
        return;
    }


    __HAL_UART_CLEAR_FLAG(
        huart,
        UART_CLEAR_PEF |
        UART_CLEAR_FEF |
        UART_CLEAR_NEF |
        UART_CLEAR_OREF |
        UART_CLEAR_RTOF
    );

    huart->ErrorCode = HAL_UART_ERROR_NONE;

    HAL_UARTEx_ReceiveToIdle_DMA(
        huart,
        Device_List[id].rx_buffer[Device_List[id].rx_buffer_use],
        rx_buffer_size
    );
}

// void UART_data_process_over(UART_ID id)
// {
//     Device_List[id].process_flag = 0;
// }

void UART_get_status(UART_ID id, int8_t* get_buf)
{
    *get_buf = Device_List[id].status;
}
