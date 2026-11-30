#include "debug_port.h"
#include "usbd_cdc_if.h"
#include <stdarg.h>
#include <stdio.h>

static DebugPort debug_port = DEBUG_PORT_USB;
static UART_ID debug_uart_id = UART_1;

void Debug_Init(DebugPort port, UART_ID uart_id)//两个一样的函数是何意味啊。。。
{
    debug_port = port;
    debug_uart_id = uart_id;
}

void Debug_SetPort(DebugPort port, UART_ID uart_id)
{
    debug_port = port;
    debug_uart_id = uart_id;
}

int Debug_Send(uint8_t *data, uint16_t length)
{
    int result;

    if (data == NULL || length == 0)
    {
        return -1;
    }

    if (debug_port == DEBUG_PORT_UART)
    {
        result = UART_DMA_Transmit(debug_uart_id, data, length);
        if (result > 0)
        {
            return 0;
        }

        return result;
    }

    if (debug_port == DEBUG_PORT_USB)
    {
        return UsbCdc_Send(data, length);
    }

    return -1;
}

int Debug_Printf(const char *format, ...)
{
    char buffer[128];
    va_list arg;
    int length;

    if (format == NULL)
    {
        return -1;
    }

    va_start(arg, format);
    length = vsnprintf(buffer, sizeof(buffer), format, arg);
    va_end(arg);

    if (length <= 0)
    {
        return -1;
    }
    if (length >= (int)sizeof(buffer))
    {
        length = sizeof(buffer) - 1;
    }

    return Debug_Send((uint8_t *)buffer, (uint16_t)length);
}

int Debug_Read(uint8_t *data, uint16_t max_length)
{
    if (debug_port != DEBUG_PORT_USB)
    {
        return -1;
    }

    return UsbCdc_Read(data, max_length);
}

int Debug_IsConnected(void)
{
    if (debug_port == DEBUG_PORT_USB)
    {
        return UsbCdc_IsConnected();
    }

    /* UART没有USB这种枚举连接状态，配置有效就先视为已连接 */
    if (debug_port == DEBUG_PORT_UART && debug_uart_id >= UART_1 && debug_uart_id <= UART_10)
    {
        return 1;
    }

    return 0;
}

uint32_t Debug_GetTxLost(void)
{
    if (debug_port == DEBUG_PORT_USB)
    {
        return UsbCdc_GetTxLost();
    }

    return 0;
}

uint32_t Debug_GetRxLost(void)
{
    if (debug_port == DEBUG_PORT_USB)
    {
        return UsbCdc_GetRxLost();
    }

    return 0;
}
