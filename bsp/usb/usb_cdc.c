#include "usb_cdc.h"

#include "FreeRTOS.h"
#include "task.h"
#include "usbd_core.h"
#include "usbd_cdc_acm.h"

#include <string.h>

#include "stm32h7xx_hal.h"

#define USB_CDC_BUSID              0U

#define USB_CDC_IN_EP              0x81U
#define USB_CDC_OUT_EP             0x02U
#define USB_CDC_INT_EP             0x83U

#define USB_CDC_RX_PACKET_SIZE     64U
#define USB_CDC_RX_BUFFER_SIZE     1024U
#define USB_CDC_TX_BUFFER_SIZE     1024U

#define USB_CDC_RX_BUFFER_MASK     (USB_CDC_RX_BUFFER_SIZE - 1U)

#define USB_CDC_VID               0xFFFFU
#define USB_CDC_PID               0xFFFFU
#define USB_CDC_MAX_POWER         100U
#define USB_CDC_LANGID_STRING     1033U

#define USB_CDC_CONFIG_SIZE       (9U + CDC_ACM_DESCRIPTOR_LEN)

#if ((USB_CDC_RX_BUFFER_SIZE & USB_CDC_RX_BUFFER_MASK) != 0U)
#error "USB_CDC_RX_BUFFER_SIZE must be a power of two"
#endif

static const uint8_t device_descriptor[] = {
    USB_DEVICE_DESCRIPTOR_INIT(USB_2_0, 0xEF, 0x02, 0x01,
                               USB_CDC_VID, USB_CDC_PID, 0x0100, 0x01)
};

static const uint8_t config_descriptor_hs[] = {
    USB_CONFIG_DESCRIPTOR_INIT(USB_CDC_CONFIG_SIZE, 0x02, 0x01,
                               USB_CONFIG_BUS_POWERED, USB_CDC_MAX_POWER),
    CDC_ACM_DESCRIPTOR_INIT(0x00, USB_CDC_INT_EP, USB_CDC_OUT_EP,
                            USB_CDC_IN_EP, USB_BULK_EP_MPS_HS, 0x02)
};

static const uint8_t config_descriptor_fs[] = {
    USB_CONFIG_DESCRIPTOR_INIT(USB_CDC_CONFIG_SIZE, 0x02, 0x01,
                               USB_CONFIG_BUS_POWERED, USB_CDC_MAX_POWER),
    CDC_ACM_DESCRIPTOR_INIT(0x00, USB_CDC_INT_EP, USB_CDC_OUT_EP,
                            USB_CDC_IN_EP, USB_BULK_EP_MPS_FS, 0x02)
};

static const uint8_t device_quality_descriptor[] = {
    USB_DEVICE_QUALIFIER_DESCRIPTOR_INIT(USB_2_0, 0xEF, 0x02, 0x01, 0x01)
};

static const uint8_t other_speed_config_descriptor_hs[] = {
    USB_OTHER_SPEED_CONFIG_DESCRIPTOR_INIT(USB_CDC_CONFIG_SIZE, 0x02, 0x01,
                                           USB_CONFIG_BUS_POWERED, USB_CDC_MAX_POWER),
    CDC_ACM_DESCRIPTOR_INIT(0x00, USB_CDC_INT_EP, USB_CDC_OUT_EP,
                            USB_CDC_IN_EP, USB_BULK_EP_MPS_FS, 0x02)
};

static const uint8_t other_speed_config_descriptor_fs[] = {
    USB_OTHER_SPEED_CONFIG_DESCRIPTOR_INIT(USB_CDC_CONFIG_SIZE, 0x02, 0x01,
                                           USB_CONFIG_BUS_POWERED, USB_CDC_MAX_POWER),
    CDC_ACM_DESCRIPTOR_INIT(0x00, USB_CDC_INT_EP, USB_CDC_OUT_EP,
                            USB_CDC_IN_EP, USB_BULK_EP_MPS_HS, 0x02)
};

static const char *string_descriptors[] = {
    (const char[]){ 0x09, 0x04 },
    "Tiangong University",
    "STM32H723 USB CDC",
    "EXAM20261205"
};

USB_NOCACHE_RAM_SECTION USB_MEM_ALIGNX
static uint8_t usb_cdc_rx_packet[USB_CDC_RX_PACKET_SIZE];

USB_NOCACHE_RAM_SECTION USB_MEM_ALIGNX
static uint8_t usb_cdc_tx_buffer[USB_CDC_TX_BUFFER_SIZE];

static uint8_t usb_cdc_rx_buffer[USB_CDC_RX_BUFFER_SIZE];
static volatile uint32_t usb_cdc_rx_head = 0U;
static volatile uint32_t usb_cdc_rx_tail = 0U;
static volatile uint32_t usb_cdc_rx_overflow = 0U;

static volatile bool usb_cdc_tx_busy = false;
static volatile bool usb_cdc_configured = false;
static volatile bool usb_cdc_rx_armed = false;
static volatile bool usb_cdc_dtr = false;
static bool usb_cdc_initialized = false;

static struct usbd_interface usb_cdc_intf0;
static struct usbd_interface usb_cdc_intf1;

static void usb_cdc_reset_buffers(void)
{
    usb_cdc_rx_head = 0U;
    usb_cdc_rx_tail = 0U;
    usb_cdc_rx_overflow = 0U;
    usb_cdc_tx_busy = false;
    usb_cdc_rx_armed = false;
}

static int usb_cdc_start_read(void)
{
    int result;

    result = usbd_ep_start_read(USB_CDC_BUSID, USB_CDC_OUT_EP,
                                usb_cdc_rx_packet, USB_CDC_RX_PACKET_SIZE);
    usb_cdc_rx_armed = (result == 0);
    return result;
}

static void usb_cdc_bulk_out_callback(uint8_t busid, uint8_t ep,
                                      uint32_t nbytes)
{
    uint32_t i;
    uint32_t used;

    (void)busid;
    (void)ep;

    if (nbytes > USB_CDC_RX_PACKET_SIZE) {
        nbytes = USB_CDC_RX_PACKET_SIZE;
    }

    used = (usb_cdc_rx_head - usb_cdc_rx_tail) & USB_CDC_RX_BUFFER_MASK;

    if ((used + nbytes) < USB_CDC_RX_BUFFER_SIZE) {
        for (i = 0U; i < nbytes; i++) {
            usb_cdc_rx_buffer[usb_cdc_rx_head] = usb_cdc_rx_packet[i];
            usb_cdc_rx_head = (usb_cdc_rx_head + 1U) & USB_CDC_RX_BUFFER_MASK;
        }
    } else {
        usb_cdc_rx_overflow += nbytes;
    }

    /* Keep one OUT transfer armed so the next host packet has somewhere to go. */
    if (usb_cdc_start_read() != 0) {
        usb_cdc_configured = false;
    }
}

static void usb_cdc_bulk_in_callback(uint8_t busid, uint8_t ep,
                                     uint32_t nbytes)
{
    uint16_t packet_size;

    packet_size = usbd_get_ep_mps(busid, ep);

    if ((nbytes != 0U) && ((nbytes % packet_size) == 0U)) {
        if (usbd_ep_start_write(busid, USB_CDC_IN_EP, NULL, 0U) < 0) {
            usb_cdc_tx_busy = false;
        }
    } else {
        usb_cdc_tx_busy = false;
    }
}

static struct usbd_endpoint usb_cdc_out_ep = {
    .ep_addr = USB_CDC_OUT_EP,
    .ep_cb = usb_cdc_bulk_out_callback
};

static struct usbd_endpoint usb_cdc_in_ep = {
    .ep_addr = USB_CDC_IN_EP,
    .ep_cb = usb_cdc_bulk_in_callback
};

static const uint8_t *usb_cdc_device_descriptor(uint8_t speed)
{
    (void)speed;
    return device_descriptor;
}

static const uint8_t *usb_cdc_config_descriptor(uint8_t speed)
{
    if (speed == USB_SPEED_HIGH) {
        return config_descriptor_hs;
    }
    if (speed == USB_SPEED_FULL) {
        return config_descriptor_fs;
    }
    return NULL;
}

static const uint8_t *usb_cdc_device_quality_descriptor(uint8_t speed)
{
    (void)speed;
    return device_quality_descriptor;
}

static const uint8_t *usb_cdc_other_speed_descriptor(uint8_t speed)
{
    if (speed == USB_SPEED_HIGH) {
        return other_speed_config_descriptor_hs;
    }
    if (speed == USB_SPEED_FULL) {
        return other_speed_config_descriptor_fs;
    }
    return NULL;
}

static const char *usb_cdc_string_descriptor(uint8_t speed, uint8_t index)
{
    (void)speed;

    if (index >= (sizeof(string_descriptors) / sizeof(string_descriptors[0]))) {
        return NULL;
    }
    return string_descriptors[index];
}

static const struct usb_descriptor usb_cdc_descriptor = {
    .device_descriptor_callback = usb_cdc_device_descriptor,
    .config_descriptor_callback = usb_cdc_config_descriptor,
    .device_quality_descriptor_callback = usb_cdc_device_quality_descriptor,
    .other_speed_descriptor_callback = usb_cdc_other_speed_descriptor,
    .string_descriptor_callback = usb_cdc_string_descriptor
};

static void usb_cdc_event_callback(uint8_t busid, uint8_t event)
{
    switch (event) {
        case USBD_EVENT_CONFIGURED:
            usb_cdc_reset_buffers();
            if (usb_cdc_start_read() == 0) {
                usb_cdc_configured = true;
            } else {
                usb_cdc_configured = false;
            }
            break;

        case USBD_EVENT_RESET:
        case USBD_EVENT_DISCONNECTED:
            usb_cdc_configured = false;
            usb_cdc_dtr = false;
            usb_cdc_reset_buffers();
            break;

        default:
            (void)busid;
            break;
    }
}

int USB_CDC_Init(void)
{
    int result;

    if (usb_cdc_initialized) {
        return USB_CDC_OK;
    }

    usb_cdc_reset_buffers();

    usbd_desc_register(USB_CDC_BUSID, &usb_cdc_descriptor);
    usbd_add_interface(USB_CDC_BUSID,
                       usbd_cdc_acm_init_intf(USB_CDC_BUSID, &usb_cdc_intf0));
    usbd_add_interface(USB_CDC_BUSID,
                       usbd_cdc_acm_init_intf(USB_CDC_BUSID, &usb_cdc_intf1));
    usbd_add_endpoint(USB_CDC_BUSID, &usb_cdc_out_ep);
    usbd_add_endpoint(USB_CDC_BUSID, &usb_cdc_in_ep);

    result = usbd_initialize(USB_CDC_BUSID, USB_OTG_HS_PERIPH_BASE,
                             usb_cdc_event_callback);
    if (result < 0) {
        return USB_CDC_ERROR;
    }

    usb_cdc_initialized = true;
    return USB_CDC_OK;
}

bool USB_CDC_IsReady(void)
{
    return usb_cdc_initialized && usb_cdc_configured && usb_cdc_rx_armed;
}

int USB_CDC_Send(const uint8_t *data, uint32_t length)
{
    int result;

    if ((data == NULL) && (length != 0U)) {
        return USB_CDC_ERROR;
    }
    if (length > USB_CDC_TX_BUFFER_SIZE) {
        return USB_CDC_DATA_TOO_LONG;
    }
    taskENTER_CRITICAL();
    if (!usb_cdc_initialized || !usb_cdc_configured || !usb_cdc_rx_armed) {
        taskEXIT_CRITICAL();
        return USB_CDC_NOT_READY;
    }
    if (usb_cdc_tx_busy) {
        taskEXIT_CRITICAL();
        /* The previous Bulk IN transfer is not complete. Retry later. */
        return USB_CDC_BUSY;
    }
    usb_cdc_tx_busy = true;

    if (length != 0U) {
        memcpy(usb_cdc_tx_buffer, data, length);
    }

    result = usbd_ep_start_write(USB_CDC_BUSID, USB_CDC_IN_EP,
                                 usb_cdc_tx_buffer, length);
    if (result < 0) {
        usb_cdc_tx_busy = false;
        taskEXIT_CRITICAL();
        return USB_CDC_ERROR;
    }
    taskEXIT_CRITICAL();

    return USB_CDC_OK;
}

uint32_t USB_CDC_Read(uint8_t *data, uint32_t max_length)
{
    uint32_t available;
    uint32_t count;
    uint32_t i;

    if ((data == NULL) || (max_length == 0U)) {
        return 0U;
    }

    taskENTER_CRITICAL();

    available = (usb_cdc_rx_head - usb_cdc_rx_tail) & USB_CDC_RX_BUFFER_MASK;
    count = available;
    if (count > max_length) {
        count = max_length;
    }

    for (i = 0U; i < count; i++) {
        data[i] = usb_cdc_rx_buffer[usb_cdc_rx_tail];
        usb_cdc_rx_tail = (usb_cdc_rx_tail + 1U) & USB_CDC_RX_BUFFER_MASK;
    }

    taskEXIT_CRITICAL();

    return count;
}

uint32_t USB_CDC_GetRxOverflow(void)
{
    uint32_t overflow;

    taskENTER_CRITICAL();
    overflow = usb_cdc_rx_overflow;
    taskEXIT_CRITICAL();

    return overflow;
}

void usbd_cdc_acm_set_dtr(uint8_t busid, uint8_t intf, bool dtr)
{
    (void)busid;
    (void)intf;
    usb_cdc_dtr = dtr;
}

void usbd_cdc_acm_set_line_coding(uint8_t busid, uint8_t intf,
                                  struct cdc_line_coding *line_coding)
{
    (void)busid;
    (void)intf;
    (void)line_coding;
}
