//
// Created by 30547 on 2026/12/9.
//

#ifndef EXAM_2_LEARN_USB_CDC_H
#define EXAM_2_LEARN_USB_CDC_H

#include <stdint.h>
#include "stm32h723xx.h"
#include "usbd_core.h"
#include "usbd_cdc_acm.h"
#include <stdio.h>
#include <stdarg.h>
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>


typedef void (*usb_cdc_rx_callback_t)(const uint8_t *data, uint32_t len);

void usb_cdc_init(void);
void usb_cdc_register_rx_callback(usb_cdc_rx_callback_t callback);
int usb_cdc_send(const uint8_t *data, uint32_t len);
int usb_cdc_printf(const char *format, ...);

#endif //EXAM_2_LEARN_USB_CDC_H
