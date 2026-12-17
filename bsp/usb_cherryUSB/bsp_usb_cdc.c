#include "bsp_usb_cdc.h"
#include "freertos_critical.h"

#define CDC_IN_EP   0x81
#define CDC_OUT_EP  0x02
#define CDC_INT_EP  0x83

#define USBD_VID        0xFFFF
#define USBD_PID        0xFFFF
#define USBD_MAX_POWER  100

#define CDC_MAX_MPS     64
#define USB_CONFIG_SIZE (9 + CDC_ACM_DESCRIPTOR_LEN)

static struct usbd_interface cdc_comm_interface;
static struct usbd_interface cdc_data_interface;

static USB_NOCACHE_RAM_SECTION USB_MEM_ALIGNX
uint8_t cdc_rx_buffer[2][CDC_MAX_MPS];
static uint8_t cdc_rx_active = 0;
static usb_cdc_rx_callback_t cdc_rx_callback = 0;


#define CDC_TX_BUFFER_SIZE 512U
#define CDC_TX_RING_SIZE   2048U


static USB_NOCACHE_RAM_SECTION USB_MEM_ALIGNX
uint8_t cdc_tx_buffer[CDC_TX_BUFFER_SIZE];
static uint8_t cdc_tx_ring[CDC_TX_RING_SIZE];
static volatile uint32_t cdc_tx_head = 0;
static volatile uint32_t cdc_tx_tail = 0;
static volatile uint8_t cdc_configured = 0;
static volatile uint8_t cdc_tx_busy = 0;

static const uint8_t device_descriptor[] = {
    USB_DEVICE_DESCRIPTOR_INIT(USB_2_0,
        0xEF, 0x02, 0x01,
        USBD_VID,
        USBD_PID,
        0x0100,
        0x01
    )
};

static const uint8_t config_descriptor[] = {
    USB_CONFIG_DESCRIPTOR_INIT(
        USB_CONFIG_SIZE,
        0x02,
        0x01,
        USB_CONFIG_BUS_POWERED,
        USBD_MAX_POWER
    ),

    CDC_ACM_DESCRIPTOR_INIT(
        0x00,
        CDC_INT_EP,
        CDC_OUT_EP,
        CDC_IN_EP,
        CDC_MAX_MPS,
        0x00
    )
};

static const uint8_t *device_descriptor_callback(uint8_t speed)
{
    (void)speed;
    return device_descriptor;
}

static const uint8_t *config_descriptor_callback(uint8_t speed)
{
    (void)speed;
    return config_descriptor;
}

static const char language_id[] = {
    0x09, 0x04
};

static const char *string_descriptors[] = {
    language_id,    /* 索引 0：语言 ID，0x0409 表示英文美国 */
    "Li Changyu",   /* 索引 1：制造商 */
    "USB CDC",      /* 索引 2：产品名 */
    "0001"          /* 索引 3：序列号 */
};

static const char *string_descriptor_callback(uint8_t speed, uint8_t index)
{
    (void)speed;

    if (index >= 4) {
        return NULL;
    }

    return string_descriptors[index];
}

static const struct usb_descriptor cdc_descriptor = {
    .device_descriptor_callback = device_descriptor_callback,
    .config_descriptor_callback = config_descriptor_callback,
    .string_descriptor_callback = string_descriptor_callback,

    .device_quality_descriptor_callback = NULL,
    .other_speed_descriptor_callback = NULL,
    .msosv1_descriptor = NULL,
    .msosv2_descriptor = NULL,
    .webusb_url_descriptor = NULL,
    .bos_descriptor = NULL
};





static void cdc_out_callback(uint8_t busid,uint8_t ep,uint32_t nbytes)
{
    uint8_t completed = cdc_rx_active;

    if (cdc_rx_active == 0)
    {
        cdc_rx_active = 1;
    }
    else
    {
        cdc_rx_active = 0;
    }

    usbd_ep_start_read(busid,CDC_OUT_EP,cdc_rx_buffer[cdc_rx_active],CDC_MAX_MPS);

    /*
     * 本次收到的数据在：
     * cdc_rx_buffer[completed]
     * 本次实际收到 nbytes 个字节。
     *
     * 下一步再在这里调用上层处理函数。
     */

    if (cdc_rx_callback != 0 && nbytes > 0)
    {
        cdc_rx_callback(cdc_rx_buffer[completed], nbytes);
    }

    (void)ep;

}

static void cdc_in_callback(uint8_t busid, uint8_t ep, uint32_t nbytes)
{
    UBaseType_t save_status;
    uint32_t send_len;
    uint8_t need_zlp = 0;

    save_status = freertos_enter_critical();

    /* 当前 USB 发送已经完成 */
    cdc_tx_busy = 0;

    if (cdc_configured != 0 && cdc_tx_tail != cdc_tx_head)
    {
        /* ring 里还有数据，直接继续发，不补 ZLP */
        send_len = 0;

        while (cdc_tx_tail != cdc_tx_head &&
               send_len < CDC_TX_BUFFER_SIZE)
        {
            cdc_tx_buffer[send_len] = cdc_tx_ring[cdc_tx_tail];

            send_len++;

            cdc_tx_tail++;
            if (cdc_tx_tail >= CDC_TX_RING_SIZE)
            {
                cdc_tx_tail = 0;
            }
        }

        cdc_tx_busy = 1;

        if (usbd_ep_start_write(
                busid,
                ep,
                cdc_tx_buffer,
                send_len) != 0)
        {
            if (cdc_tx_tail >= send_len)
            {
                cdc_tx_tail -= send_len;
            }
            else
            {
                cdc_tx_tail =
                    CDC_TX_RING_SIZE - (send_len - cdc_tx_tail);
            }

            cdc_tx_busy = 0;
        }

        freertos_exit_critical(save_status);
        return;
    }

    /*
     * ring 已经空了。
     * 如果刚发的正好是 64 的整数倍，需要补 ZLP。
     */
    if (nbytes != 0U && (nbytes % CDC_MAX_MPS) == 0U)
    {
        cdc_tx_busy = 1;
        need_zlp = 1;
    }

    freertos_exit_critical(save_status);

    if (need_zlp != 0)
    {
        if (usbd_ep_start_write(busid, ep, NULL, 0) != 0)
        {
            save_status = freertos_enter_critical();
            cdc_tx_busy = 0;
            freertos_exit_critical(save_status);
        }
    }
}

static struct usbd_endpoint cdc_out_endpoint = {
    .ep_addr = CDC_OUT_EP,
    .ep_cb = cdc_out_callback
};

static struct usbd_endpoint cdc_in_endpoint = {
    .ep_addr = CDC_IN_EP,
    .ep_cb = cdc_in_callback
};



static void usbd_event_handler(uint8_t busid, uint8_t event)
{

    UBaseType_t save_status;
    switch (event)
    {

    case USBD_EVENT_CONFIGURED:

        save_status = freertos_enter_critical();

        /* 新连接建立，旧发送队列全部作废 */
        cdc_tx_head = 0;
        cdc_tx_tail = 0;
        cdc_tx_busy = 0;
        cdc_configured = 1;

        cdc_rx_active = 0;

        freertos_exit_critical(save_status);


        usbd_ep_start_read(busid,CDC_OUT_EP,cdc_rx_buffer[cdc_rx_active],CDC_MAX_MPS);
        break;

    case USBD_EVENT_RESET:
    case USBD_EVENT_DISCONNECTED:
    case USBD_EVENT_DEINIT:
        save_status = freertos_enter_critical();

        /* 连接已经失效，所有 USB 收发状态清空 */
        cdc_configured = 0;
        cdc_tx_head = 0;
        cdc_tx_tail = 0;
        cdc_tx_busy = 0;
        cdc_rx_active = 0;

        freertos_exit_critical(save_status);
        break;

    default:
        break;
    }
}

void usb_cdc_init(void)
{
    usbd_desc_register(0, &cdc_descriptor);

    usbd_add_interface(
        0,
        usbd_cdc_acm_init_intf(0, &cdc_comm_interface)
    );

    usbd_add_interface(
        0,
        usbd_cdc_acm_init_intf(0, &cdc_data_interface)
    );
    usbd_add_endpoint(0, &cdc_out_endpoint);
    usbd_add_endpoint(0, &cdc_in_endpoint);

    usbd_initialize(
    0,
    (uintptr_t)USB_OTG_HS_PERIPH_BASE,
    usbd_event_handler
);
}

void usb_cdc_register_rx_callback(usb_cdc_rx_callback_t callback)
{
    cdc_rx_callback = callback;
}

int usb_cdc_send(const uint8_t *data, uint32_t len)
{
    uint32_t used;
    uint32_t free_space;
    uint32_t send_len;
    UBaseType_t save_status;

    if (data == NULL || len == 0U)
    {
        return -1;
    }

    save_status = freertos_enter_critical();

    if (cdc_configured == 0)
    {
        freertos_exit_critical(save_status);
        return -2;
    }

    /* 计算环形队列已经使用了多少字节 */
    used = (cdc_tx_head >= cdc_tx_tail)
         ? (cdc_tx_head - cdc_tx_tail)
         : (CDC_TX_RING_SIZE - cdc_tx_tail + cdc_tx_head);

    /* 留一个空位置，用来区分队列空和队列满 */
    free_space = CDC_TX_RING_SIZE - used - 1U;

    if (len > free_space)
    {
        freertos_exit_critical(save_status);
        return -3;
    }

    /* 把新数据放进发送环形队列 */
    for (uint32_t i = 0; i < len; i++)
    {
        cdc_tx_ring[cdc_tx_head] = data[i];

        cdc_tx_head++;
        if (cdc_tx_head >= CDC_TX_RING_SIZE)
        {
            cdc_tx_head = 0;
        }
    }

    /* USB 不忙，就立刻取一批数据开始发送 */
    if (cdc_tx_busy == 0)
    {
        send_len = 0;

        while (cdc_tx_tail != cdc_tx_head &&
               send_len < CDC_TX_BUFFER_SIZE)
        {
            cdc_tx_buffer[send_len] = cdc_tx_ring[cdc_tx_tail];

            send_len++;

            cdc_tx_tail++;
            if (cdc_tx_tail >= CDC_TX_RING_SIZE)
            {
                cdc_tx_tail = 0;
            }
        }

        cdc_tx_busy = 1;

        if (usbd_ep_start_write(
                0,
                CDC_IN_EP,
                cdc_tx_buffer,
                send_len) != 0)
        {
            /* 启动失败，把 tail 退回本次取走的位置 */
            if (cdc_tx_tail >= send_len)
            {
                cdc_tx_tail -= send_len;
            }
            else
            {
                cdc_tx_tail =
                    CDC_TX_RING_SIZE - (send_len - cdc_tx_tail);
            }

            cdc_tx_busy = 0;

            freertos_exit_critical(save_status);
            return -4;
        }
    }

    freertos_exit_critical(save_status);

    return 1;
}

int usb_cdc_printf(const char *format, ...)
{
    if (format == NULL)
    {
        return -5;
    }

    char buffer[128];
    va_list arg;

    va_start(arg, format);
    int len = vsnprintf(buffer, sizeof(buffer), format, arg);
    va_end(arg);

    if (len > 0)
    {
        /* 格式化后的内容太长时，只发送缓冲区里实际保存的部分 */
        if (len >= (int)sizeof(buffer))
        {
            len = sizeof(buffer) - 1;
        }

        int back = usb_cdc_send(
            (const uint8_t *)buffer,
            (uint32_t)len
        );

        return back;
    }
    else
    {
        return -6;
    }
}