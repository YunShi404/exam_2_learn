#ifndef DEBUG_PORT_H
#define DEBUG_PORT_H

#include <stdint.h>
#include "freertos_uart.h"

typedef enum
{
    DEBUG_PORT_UART = 0,
    DEBUG_PORT_USB
} DebugPort;

void Debug_Init(DebugPort port, UART_ID uart_id);
void Debug_SetPort(DebugPort port, UART_ID uart_id);
int Debug_Send(uint8_t *data, uint16_t length);
int Debug_Printf(const char *format, ...);
int Debug_Read(uint8_t *data, uint16_t max_length);
int Debug_IsConnected(void);
uint32_t Debug_GetTxLost(void);
uint32_t Debug_GetRxLost(void);

#endif
