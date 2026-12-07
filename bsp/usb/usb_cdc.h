#ifndef BSP_USB_CDC_H
#define BSP_USB_CDC_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define USB_CDC_OK                 0
#define USB_CDC_ERROR             -1
#define USB_CDC_BUSY              -2
#define USB_CDC_NOT_READY         -3
#define USB_CDC_DATA_TOO_LONG     -4

int USB_CDC_Init(void);
bool USB_CDC_IsReady(void);

/*
 * Call this from a FreeRTOS task, not from an interrupt. Check
 * USB_CDC_IsReady() first. USB_CDC_BUSY means the previous Bulk IN transfer
 * has not finished; retry later instead of blocking inside the driver.
 */
int USB_CDC_Send(const uint8_t *data, uint32_t length);

/*
 * Call this from a FreeRTOS task. Use one consumer task for this ring buffer,
 * not several tasks at once.
 */
uint32_t USB_CDC_Read(uint8_t *data, uint32_t max_length);

/* Bytes dropped because the RX ring buffer was full. */
uint32_t USB_CDC_GetRxOverflow(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_USB_CDC_H */
