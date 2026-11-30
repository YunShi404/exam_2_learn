/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : usbd_cdc_if.c
  * @version        : v1.0_Cube
  * @brief          : Usb device for Virtual Com Port.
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
#include "usbd_cdc_if.h"

/* USER CODE BEGIN INCLUDE */
#include "FreeRTOS.h"
#include "task.h"
/* USER CODE END INCLUDE */

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/

/* USER CODE BEGIN PV */
/* Private variables ---------------------------------------------------------*/

/* USER CODE END PV */

/** @addtogroup STM32_USB_OTG_DEVICE_LIBRARY
  * @brief Usb device library.
  * @{
  */

/** @addtogroup USBD_CDC_IF
  * @{
  */

/** @defgroup USBD_CDC_IF_Private_TypesDefinitions USBD_CDC_IF_Private_TypesDefinitions
  * @brief Private types.
  * @{
  */

/* USER CODE BEGIN PRIVATE_TYPES */

/* USER CODE END PRIVATE_TYPES */

/**
  * @}
  */

/** @defgroup USBD_CDC_IF_Private_Defines USBD_CDC_IF_Private_Defines
  * @brief Private defines.
  * @{
  */

/* USER CODE BEGIN PRIVATE_DEFINES */
#define USB_CDC_TX_BUF_SIZE       1024U
#define USB_CDC_RX_BUF_SIZE       1024U
#define USB_CDC_TX_CHUNK_SIZE     64U
/* USER CODE END PRIVATE_DEFINES */

/**
  * @}
  */

/** @defgroup USBD_CDC_IF_Private_Macros USBD_CDC_IF_Private_Macros
  * @brief Private macros.
  * @{
  */

/* USER CODE BEGIN PRIVATE_MACRO */

/* USER CODE END PRIVATE_MACRO */

/**
  * @}
  */

/** @defgroup USBD_CDC_IF_Private_Variables USBD_CDC_IF_Private_Variables
  * @brief Private variables.
  * @{
  */

/* Create buffer for reception and transmission           */
/* It's up to user to redefine and/or remove those define */
/** Received data over USB are stored in this buffer      */
uint8_t UserRxBufferHS[APP_RX_DATA_SIZE];

/** Data to send over USB CDC are stored in this buffer   */
uint8_t UserTxBufferHS[APP_TX_DATA_SIZE];

/* USER CODE BEGIN PRIVATE_VARIABLES */
/* 发送环形队列：上层调用UsbCdc_Send时先放这里 */
static uint8_t UsbTxBuf[USB_CDC_TX_BUF_SIZE];
static volatile uint16_t UsbTxHead = 0;
static volatile uint16_t UsbTxTail = 0;
static volatile uint8_t UsbTxBusy = 0;

/* 接收环形队列：USB中断收到一包后拆成字节放这里 */
static uint8_t UsbRxBuf[USB_CDC_RX_BUF_SIZE];
static volatile uint16_t UsbRxHead = 0;
static volatile uint16_t UsbRxTail = 0;

static volatile uint32_t UsbTxLost = 0;
static volatile uint32_t UsbRxLost = 0;
/* USER CODE END PRIVATE_VARIABLES */

/**
  * @}
  */

/** @defgroup USBD_CDC_IF_Exported_Variables USBD_CDC_IF_Exported_Variables
  * @brief Public variables.
  * @{
  */

extern USBD_HandleTypeDef hUsbDeviceHS;

/* USER CODE BEGIN EXPORTED_VARIABLES */

/* USER CODE END EXPORTED_VARIABLES */

/**
  * @}
  */

/** @defgroup USBD_CDC_IF_Private_FunctionPrototypes USBD_CDC_IF_Private_FunctionPrototypes
  * @brief Private functions declaration.
  * @{
  */

static int8_t CDC_Init_HS(void);
static int8_t CDC_DeInit_HS(void);
static int8_t CDC_Control_HS(uint8_t cmd, uint8_t* pbuf, uint16_t length);
static int8_t CDC_Receive_HS(uint8_t* pbuf, uint32_t *Len);
static int8_t CDC_TransmitCplt_HS(uint8_t *pbuf, uint32_t *Len, uint8_t epnum);

/* USER CODE BEGIN PRIVATE_FUNCTIONS_DECLARATION */

/* USER CODE END PRIVATE_FUNCTIONS_DECLARATION */

/**
  * @}
  */

USBD_CDC_ItfTypeDef USBD_Interface_fops_HS =
{
  CDC_Init_HS,
  CDC_DeInit_HS,
  CDC_Control_HS,
  CDC_Receive_HS,
  CDC_TransmitCplt_HS
};

/* Private functions ---------------------------------------------------------*/

/**
  * @brief  Initializes the CDC media low layer over the USB HS IP
  * @retval USBD_OK if all operations are OK else USBD_FAIL
  */
static int8_t CDC_Init_HS(void)
{
  /* USER CODE BEGIN 8 */
  UsbTxHead = 0;
  UsbTxTail = 0;
  UsbTxBusy = 0;
  UsbRxHead = 0;
  UsbRxTail = 0;

  /* Set Application Buffers */
  USBD_CDC_SetTxBuffer(&hUsbDeviceHS, UserTxBufferHS, 0);
  USBD_CDC_SetRxBuffer(&hUsbDeviceHS, UserRxBufferHS);
  return (USBD_OK);
  /* USER CODE END 8 */
}

/**
  * @brief  DeInitializes the CDC media low layer
  * @param  None
  * @retval USBD_OK if all operations are OK else USBD_FAIL
  */
static int8_t CDC_DeInit_HS(void)
{
  /* USER CODE BEGIN 9 */
  UsbTxBusy = 0;
  return (USBD_OK);
  /* USER CODE END 9 */
}

/**
  * @brief  Manage the CDC class requests
  * @param  cmd: Command code
  * @param  pbuf: Buffer containing command data (request parameters)
  * @param  length: Number of data to be sent (in bytes)
  * @retval Result of the operation: USBD_OK if all operations are OK else USBD_FAIL
  */
static int8_t CDC_Control_HS(uint8_t cmd, uint8_t* pbuf, uint16_t length)
{
  /* USER CODE BEGIN 10 */
  switch(cmd)
  {
  case CDC_SEND_ENCAPSULATED_COMMAND:

    break;

  case CDC_GET_ENCAPSULATED_RESPONSE:

    break;

  case CDC_SET_COMM_FEATURE:

    break;

  case CDC_GET_COMM_FEATURE:

    break;

  case CDC_CLEAR_COMM_FEATURE:

    break;

  /*******************************************************************************/
  /* Line Coding Structure                                                       */
  /*-----------------------------------------------------------------------------*/
  /* Offset | Field       | Size | Value  | Description                          */
  /* 0      | dwDTERate   |   4  | Number |Data terminal rate, in bits per second*/
  /* 4      | bCharFormat |   1  | Number | Stop bits                            */
  /*                                        0 - 1 Stop bit                       */
  /*                                        1 - 1.5 Stop bits                    */
  /*                                        2 - 2 Stop bits                      */
  /* 5      | bParityType |  1   | Number | Parity                               */
  /*                                        0 - None                             */
  /*                                        1 - Odd                              */
  /*                                        2 - Even                             */
  /*                                        3 - Mark                             */
  /*                                        4 - Space                            */
  /* 6      | bDataBits  |   1   | Number Data bits (5, 6, 7, 8 or 16).          */
  /*******************************************************************************/
  case CDC_SET_LINE_CODING:

    break;

  case CDC_GET_LINE_CODING:

    break;

  case CDC_SET_CONTROL_LINE_STATE:

    break;

  case CDC_SEND_BREAK:

    break;

  default:
    break;
  }

  return (USBD_OK);
  /* USER CODE END 10 */
}

/**
  * @brief Data received over USB OUT endpoint are sent over CDC interface
  *         through this function.
  *
  *         @note
  *         This function will issue a NAK packet on any OUT packet received on
  *         USB endpoint until exiting this function. If you exit this function
  *         before transfer is complete on CDC interface (ie. using DMA controller)
  *         it will result in receiving more data while previous ones are still
  *         not sent.
  *
  * @param  Buf: Buffer of data to be received
  * @param  Len: Number of data received (in bytes)
  * @retval Result of the operation: USBD_OK if all operations are OK else USBD_FAILL
  */
static int8_t CDC_Receive_HS(uint8_t* Buf, uint32_t *Len)
{
  /* USER CODE BEGIN 11 */
  UBaseType_t save_status;
  uint32_t i;
  uint16_t next_head;

  save_status = taskENTER_CRITICAL_FROM_ISR();
  for (i = 0; i < *Len; i++)
  {
    next_head = (uint16_t)((UsbRxHead + 1U) % USB_CDC_RX_BUF_SIZE);
    if (next_head == UsbRxTail)
    {
      /* 接收队列满，后面的字节只能丢掉 */
      UsbRxLost = UsbRxLost + (*Len - i);
      break;
    }

    UsbRxBuf[UsbRxHead] = Buf[i];
    UsbRxHead = next_head;
  }
  taskEXIT_CRITICAL_FROM_ISR(save_status);

  USBD_CDC_SetRxBuffer(&hUsbDeviceHS, UserRxBufferHS);
  USBD_CDC_ReceivePacket(&hUsbDeviceHS);
  return (USBD_OK);
  /* USER CODE END 11 */
}

/**
  * @brief  Data to send over USB IN endpoint are sent over CDC interface
  *         through this function.
  * @param  Buf: Buffer of data to be sent
  * @param  Len: Number of data to be sent (in bytes)
  * @retval Result of the operation: USBD_OK if all operations are OK else USBD_FAIL or USBD_BUSY
  */
uint8_t CDC_Transmit_HS(uint8_t* Buf, uint16_t Len)
{
  uint8_t result = USBD_OK;
  /* USER CODE BEGIN 12 */
  USBD_CDC_HandleTypeDef *hcdc;

  if (hUsbDeviceHS.dev_state != USBD_STATE_CONFIGURED)
  {
    return USBD_FAIL;
  }

  hcdc = (USBD_CDC_HandleTypeDef*)hUsbDeviceHS.pClassData;
  if (hcdc == NULL)
  {
    return USBD_FAIL;
  }

  if (hcdc->TxState != 0)
  {
    return USBD_BUSY;
  }
  USBD_CDC_SetTxBuffer(&hUsbDeviceHS, Buf, Len);
  result = USBD_CDC_TransmitPacket(&hUsbDeviceHS);
  /* USER CODE END 12 */
  return result;
}

/**
  * @brief  CDC_TransmitCplt_HS
  *         Data transmitted callback
  *
  *         @note
  *         This function is IN transfer complete callback used to inform user that
  *         the submitted Data is successfully sent over USB.
  *
  * @param  Buf: Buffer of data to be received
  * @param  Len: Number of data received (in bytes)
  * @retval Result of the operation: USBD_OK if all operations are OK else USBD_FAIL
  */
static int8_t CDC_TransmitCplt_HS(uint8_t *Buf, uint32_t *Len, uint8_t epnum)
{
  uint8_t result = USBD_OK;
  /* USER CODE BEGIN 14 */
  UBaseType_t save_status;
  uint16_t length = 0;
  uint8_t usb_result;

  UNUSED(Buf);
  UNUSED(Len);
  UNUSED(epnum);

  /* 一个64字节包发完，再从环形队列拼下一包 */
  save_status = taskENTER_CRITICAL_FROM_ISR();
  while (UsbTxTail != UsbTxHead && length < USB_CDC_TX_CHUNK_SIZE)
  {
    UserTxBufferHS[length] = UsbTxBuf[UsbTxTail];
    length++;
    UsbTxTail = (uint16_t)((UsbTxTail + 1U) % USB_CDC_TX_BUF_SIZE);
  }

  if (length == 0)
  {
    UsbTxBusy = 0;
    taskEXIT_CRITICAL_FROM_ISR(save_status);
    return result;
  }
  taskEXIT_CRITICAL_FROM_ISR(save_status);

  usb_result = CDC_Transmit_HS(UserTxBufferHS, length);
  if (usb_result != USBD_OK)
  {
    /* 启动下一包失败，把已经取出的数据退回队列 */
    save_status = taskENTER_CRITICAL_FROM_ISR();
    if (UsbTxTail >= length)
    {
      UsbTxTail = (uint16_t)(UsbTxTail - length);
    }
    else
    {
      UsbTxTail = (uint16_t)(USB_CDC_TX_BUF_SIZE - (length - UsbTxTail));
    }
    UsbTxBusy = 0;
    UsbTxLost = UsbTxLost + length;
    taskEXIT_CRITICAL_FROM_ISR(save_status);
  }
  /* USER CODE END 14 */
  return result;
}

/* USER CODE BEGIN PRIVATE_FUNCTIONS_IMPLEMENTATION */
int UsbCdc_Send(uint8_t *data, uint16_t length)
{
  USBD_CDC_HandleTypeDef *hcdc;
  uint16_t used;
  uint16_t free_size;
  uint16_t copy_length;
  uint16_t i;
  uint8_t result;

  if (data == NULL || length == 0)
  {
    return -1;
  }

  if (hUsbDeviceHS.dev_state != USBD_STATE_CONFIGURED)
  {
    UsbTxLost = UsbTxLost + length;
    return -2;
  }

  hcdc = (USBD_CDC_HandleTypeDef*)hUsbDeviceHS.pClassData;
  if (hcdc == NULL)
  {
    UsbTxLost = UsbTxLost + length;
    return -2;
  }

  taskENTER_CRITICAL();
  if (UsbTxHead >= UsbTxTail)
  {
    used = (uint16_t)(UsbTxHead - UsbTxTail);
  }
  else
  {
    used = (uint16_t)(USB_CDC_TX_BUF_SIZE - UsbTxTail + UsbTxHead);
  }
  free_size = (uint16_t)(USB_CDC_TX_BUF_SIZE - used - 1U);

  if (length > free_size)
  {
    UsbTxLost = UsbTxLost + length;
    taskEXIT_CRITICAL();
    return -3;
  }

  for (i = 0; i < length; i++)
  {
    UsbTxBuf[UsbTxHead] = data[i];
    UsbTxHead = (uint16_t)((UsbTxHead + 1U) % USB_CDC_TX_BUF_SIZE);
  }

  if (UsbTxBusy != 0)
  {
    /* USB正在发，数据已经进队列，等发完中断接着取 */
    taskEXIT_CRITICAL();
    return 0;
  }

  UsbTxBusy = 1;
  copy_length = 0;
  while (UsbTxTail != UsbTxHead && copy_length < USB_CDC_TX_CHUNK_SIZE)
  {
    UserTxBufferHS[copy_length] = UsbTxBuf[UsbTxTail];
    copy_length++;
    UsbTxTail = (uint16_t)((UsbTxTail + 1U) % USB_CDC_TX_BUF_SIZE);
  }
  taskEXIT_CRITICAL();

  /* CDC底层只保存指针，所以这里传长期有效的UserTxBufferHS */
  result = CDC_Transmit_HS(UserTxBufferHS, copy_length);
  if (result == USBD_BUSY)
  {
    taskENTER_CRITICAL();
    if (UsbTxTail >= copy_length)//尾指针复位
    {
      UsbTxTail = (uint16_t)(UsbTxTail - copy_length);
    }
    else
    {
      UsbTxTail = (uint16_t)(USB_CDC_TX_BUF_SIZE - (copy_length - UsbTxTail));
    }
    UsbTxBusy = 0;
    taskEXIT_CRITICAL();
    return -3;
  }
  if (result != USBD_OK)
  {
    taskENTER_CRITICAL();
    if (UsbTxTail >= copy_length)//尾指针复位
    {
      UsbTxTail = (uint16_t)(UsbTxTail - copy_length);
    }
    else
    {
      UsbTxTail = (uint16_t)(USB_CDC_TX_BUF_SIZE - (copy_length - UsbTxTail));
    }
    UsbTxBusy = 0;
    UsbTxLost = UsbTxLost + copy_length;
    taskEXIT_CRITICAL();
    return -4;
  }
  return 0;
}

int UsbCdc_Read(uint8_t *data, uint16_t max_length)
{
  uint16_t count = 0;

  if (data == NULL || max_length == 0)
  {
    return -1;
  }


  taskENTER_CRITICAL();
  while (UsbRxTail != UsbRxHead && count < max_length)
  {
    data[count] = UsbRxBuf[UsbRxTail];
    count++;
    UsbRxTail = (uint16_t)((UsbRxTail + 1U) % USB_CDC_RX_BUF_SIZE);
  }
  taskEXIT_CRITICAL();

  return count;
}

int UsbCdc_IsConnected(void)
{
  if (hUsbDeviceHS.dev_state == USBD_STATE_CONFIGURED)
  {
    return 1;
  }

  return 0;
}

uint32_t UsbCdc_GetTxLost(void)
{
  return UsbTxLost;
}

uint32_t UsbCdc_GetRxLost(void)
{
  return UsbRxLost;
}
/* USER CODE END PRIVATE_FUNCTIONS_IMPLEMENTATION */

/**
  * @}
  */

/**
  * @}
  */
