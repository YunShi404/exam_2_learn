//
// Created by 30547 on 2026/11/15.
//

#ifndef EXAM_2_LEARN_FREERTOS_UART_H
#define EXAM_2_LEARN_FREERTOS_UART_H

#include <stdint.h>
#include "usart.h"

#define Device_num 10
#define TX_BUF_SIZE 256
#define TX_Middle_BUF_SIZE 64
#define rx_buffer_size 256

typedef void (*p_data_process)(uint8_t* , uint16_t);

typedef struct
{
    UART_HandleTypeDef *huart;
    uint8_t TX_BUF[TX_BUF_SIZE];
    uint8_t TX_Middle_BUF[TX_Middle_BUF_SIZE];
    volatile uint16_t TX_BUF_head;
    volatile uint16_t TX_BUF_tail;
    volatile uint8_t TX_DMA_busy;
    uint8_t rx_buffer[2][rx_buffer_size];
    uint16_t len;
    uint8_t rx_buffer_use;
    p_data_process data_process;
    // volatile uint8_t process_flag ;
    // volatile uint8_t rx_buffer_used ;

    volatile uint16_t uart_rx_lost ;
    volatile uint16_t uart_tx_lost ;

    int8_t status;
} Device;

extern int8_t uart_error;
extern uint16_t uart_record_head;
extern int16_t uart_record[1024];
extern uint32_t uart_record_tick[1024];
extern uint8_t uart_record_id[1024];
extern uint8_t uart_error_count[Device_num + 1];

typedef enum
{
    UART_1 = 1,
    UART_2,
    UART_3,
    UART_4,
    UART_5,
    UART_6,
    UART_7,
    UART_8,
    UART_9,
    UART_10,
}UART_ID;




void UART_Init(UART_ID id, UART_HandleTypeDef *huart, p_data_process data_process_x);
int UART_DMA_Transmit(UART_ID id, uint8_t *data, uint32_t size);
int UART_printf_Transmit(UART_ID id, const char* format, ...);
void UART_get_status(UART_ID id, int8_t *get_buf);

#endif //EXAM_2_LEARN_FREERTOS_UART_H
