//
// Created by 30547 on 2026/11/16.
//

#include "can.h"
#include "freertos_critical.h"

CAN_struct can[CAN_NUM + 1];


int8_t can_error_record_error = 0;
int16_t can_record[1024] = {0};
uint32_t can_record_tick[1024] = {0};
int8_t can_record_name[1024] = {0};
int64_t can_record_id[1024] = {0};
uint16_t can_record_head = 0;
uint32_t can_error_count[CAN_NUM + 1] = {0};

static void CAN_record_error(CAN_name name, int64_t id, int16_t error)
{
    UBaseType_t state = freertos_enter_critical();

    if (name != FDCAN_1 && name != FDCAN_2 && name != FDCAN_3)
    {
        can_error_record_error = 1;
        freertos_exit_critical(state);
        return;
    }
    can[name].status = error;

    can_record_head++;
    if (can_record_head >= 1024)
        can_record_head = 0;
    can_record_tick[can_record_head] = HAL_GetTick();
    can_record[can_record_head] = error;
    can_record_name[can_record_head] = name;
    can_record_id[can_record_head] = id;
    can_error_count[name]++;

    freertos_exit_critical(state);
}

static uint32_t length_map_A(uint8_t l)
{
    if (l == 1) return FDCAN_DLC_BYTES_1;
    if (l == 2) return FDCAN_DLC_BYTES_2;
    if (l == 3) return FDCAN_DLC_BYTES_3;
    if (l == 4) return FDCAN_DLC_BYTES_4;
    if (l == 5) return FDCAN_DLC_BYTES_5;
    if (l == 6) return FDCAN_DLC_BYTES_6;
    if (l == 7) return FDCAN_DLC_BYTES_7;
    if (l == 8) return FDCAN_DLC_BYTES_8;
    if (l == 12) return FDCAN_DLC_BYTES_12;
    if (l == 16) return FDCAN_DLC_BYTES_16;
    if (l == 20) return FDCAN_DLC_BYTES_20;
    if (l == 24) return FDCAN_DLC_BYTES_24;
    if (l == 32) return FDCAN_DLC_BYTES_32;
    if (l == 48) return FDCAN_DLC_BYTES_48;
    if (l == 64) return FDCAN_DLC_BYTES_64;

    return UINT32_MAX;  // 非法长度
}
static uint8_t length_map_B(uint32_t l)
{
    if (l <= FDCAN_DLC_BYTES_8)  return (uint8_t)l;
    if (l == FDCAN_DLC_BYTES_12) return 12;
    if (l == FDCAN_DLC_BYTES_16) return 16;
    if (l == FDCAN_DLC_BYTES_20) return 20;
    if (l == FDCAN_DLC_BYTES_24) return 24;
    if (l == FDCAN_DLC_BYTES_32) return 32;
    if (l == FDCAN_DLC_BYTES_48) return 48;
    if (l == FDCAN_DLC_BYTES_64) return 64;

    return 0;  // 非法 DLC
}



int CAN_init(FDCAN_HandleTypeDef *hfdcan)
{
    CAN_name name = NAME_ERROR;
    if (hfdcan == &hfdcan1)     name = FDCAN_1;
    if (hfdcan == &hfdcan2)     name = FDCAN_2;
    if (hfdcan == &hfdcan3)     name = FDCAN_3;
    if (name != FDCAN_1 && name != FDCAN_2 && name != FDCAN_3)
    {
        CAN_record_error(NAME_ERROR, -1, -109);
        return -109;
    }

    can[name].filter_count = 0;
    can[name].id_num = 0;
    can[name].hfdcan = hfdcan;
    if (HAL_FDCAN_ConfigGlobalFilter(can[name].hfdcan,FDCAN_REJECT,FDCAN_REJECT,FDCAN_REJECT_REMOTE,FDCAN_REJECT_REMOTE) != HAL_OK)
    {
        CAN_record_error(name, -1, -102);
        return -102;
    }

    if (HAL_FDCAN_ConfigRxFifoOverwrite(can[name].hfdcan, FDCAN_RX_FIFO0, FDCAN_RX_FIFO_BLOCKING) != HAL_OK)
    {
        CAN_record_error(name, -1, -103);
        return -103;
    }

    if (HAL_FDCAN_ActivateNotification(can[name].hfdcan, FDCAN_IT_RX_FIFO0_NEW_MESSAGE | FDCAN_IT_RX_FIFO0_MESSAGE_LOST | FDCAN_IT_BUS_OFF, 0) != HAL_OK)
    {
        CAN_record_error(name, -1, -104);
        return -104;
    }

    if (HAL_FDCAN_Start(hfdcan) != HAL_OK)
    {
        CAN_record_error(name, -1, -105);
        return -105;
    }
    return 1;
}

int CAN_add_filter(CAN_name name, uint16_t filter_goal, uint16_t filter_mask)
{
    if (name != FDCAN_1 && name != FDCAN_2 && name != FDCAN_3)
    {
        CAN_record_error(NAME_ERROR, -1, -110);
        return -110;
    }
    if (can[name].filter_count >= 24)
    {
        CAN_record_error(name, -1, -111);
        return -111;
    }
    if ( filter_goal > 0x7FF || filter_mask > 0x7FF)
    {
        CAN_record_error(name, -1, -112);
        return -112;
    }

    FDCAN_FilterTypeDef filter = {0};
    filter.IdType       = FDCAN_STANDARD_ID;
    filter.FilterIndex  = can[name].filter_count;
    filter.FilterType   = FDCAN_FILTER_MASK;
    filter.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
    filter.FilterID1    = filter_goal;
    filter.FilterID2    = filter_mask;
    if (HAL_FDCAN_ConfigFilter(can[name].hfdcan, &filter) == HAL_OK)
    {
        can[name].filter_count++;
        return 1;
    }
    else
    {
        CAN_record_error(name, -1, -114);
        return -114;
    }
}

int CAN_id_register(CAN_name name, uint32_t id, p_can_process callback)
{
    int outcomes = CAN_add_filter(name, id, 0x7FF);
    if (outcomes == 1)
    {
        can[name].recieve_id[can[name].id_num] = id;
        can[name].can_process_callback[can[name].id_num] = callback;
        can[name].id_num++;
        if (can[name].id_num > 24)
        {
            CAN_record_error(name, -1, -101);
            return -101;
        }
    }
    return outcomes;
}

int CAN_send(CAN_name name, uint32_t message_id, uint8_t *data, uint8_t length)
{
    if (name != FDCAN_1 && name != FDCAN_2 && name != FDCAN_3)
    {
        CAN_record_error(NAME_ERROR, message_id, -108);
        return -108;
    }
    if (message_id > 0x7FF)
    {
        CAN_record_error(name, message_id, -113);
        return -113;
    }
    if (data == NULL)
    {
        CAN_record_error(name, -1, -115);
        return -115;
    }
    FDCAN_TxHeaderTypeDef tx_struct = {0};
    tx_struct.Identifier = message_id;
    tx_struct.IdType = FDCAN_STANDARD_ID;
    tx_struct.TxFrameType = FDCAN_DATA_FRAME;
    if (length_map_A(length) == UINT32_MAX)
    {
        CAN_record_error(name, message_id, -1);
        return -1;
    }
    tx_struct.DataLength = length_map_A(length);
    tx_struct.ErrorStateIndicator  = FDCAN_ESI_ACTIVE;
    tx_struct.BitRateSwitch        = length > 8 ? FDCAN_BRS_ON : FDCAN_BRS_OFF;
    tx_struct.FDFormat = length > 8 ? FDCAN_FD_CAN : FDCAN_CLASSIC_CAN;
    tx_struct.TxEventFifoControl   = FDCAN_NO_TX_EVENTS;
    tx_struct.MessageMarker        = 0x01;
    HAL_StatusTypeDef back;
    UBaseType_t state = freertos_enter_critical();
    back = HAL_FDCAN_AddMessageToTxFifoQ(can[name].hfdcan, &tx_struct, data);
    if (back == HAL_OK)
    {
        can[name].status = 1;
    }
    freertos_exit_critical(state);
    if (back == HAL_ERROR)    CAN_record_error(name, -1, -2);
    if (back == HAL_BUSY)    CAN_record_error(name, -1, -3);
    if (back == HAL_TIMEOUT)    CAN_record_error(name, -1, -4);
    if (back != HAL_OK)    return -2;
    return 1;
}

void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo0ITs)
{
    CAN_name name = NAME_ERROR;
    if (hfdcan == can[1].hfdcan)     name = FDCAN_1;
    if (hfdcan == can[2].hfdcan)     name = FDCAN_2;
    if (hfdcan == can[3].hfdcan)     name = FDCAN_3;
    if (name == NAME_ERROR)
    {
        CAN_record_error(0, -2, -106);
        return;
    }
    if (RxFifo0ITs & FDCAN_IT_RX_FIFO0_NEW_MESSAGE)
    {
        while (HAL_FDCAN_GetRxFifoFillLevel(hfdcan, FDCAN_RX_FIFO0) > 0)
        {
            FDCAN_RxHeaderTypeDef Rxstruct;
            uint8_t RxData[64];
            HAL_StatusTypeDef back;
            back = HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &Rxstruct, RxData);
            if (back != HAL_OK)
            {
                if (back == HAL_ERROR)    CAN_record_error(name, -2, -5);
                if (back == HAL_BUSY)    CAN_record_error(name, -2, -6);
                if (back == HAL_TIMEOUT)    CAN_record_error(name, -2, -7);
                break;
            }
            can[name].status = 2;
            for (uint8_t i = 0; i < can[name].id_num; i++)
            {
                if (can[name].recieve_id[i] == Rxstruct.Identifier)
                {
                    if (can[name].can_process_callback[i] != NULL)
                    {
                        can[name].can_process_callback[i](name, Rxstruct.Identifier, RxData, length_map_B(Rxstruct.DataLength));
                    }
                    break;
                }
                if (i == can[name].id_num - 1)
                {
                    CAN_record_error(name, Rxstruct.Identifier, -8);
                }
            }
        }
    }
    if (RxFifo0ITs & FDCAN_IT_RX_FIFO0_MESSAGE_LOST)
    {
        CAN_record_error(name, -1, -9);
    }
}

void HAL_FDCAN_ErrorStatusCallback(FDCAN_HandleTypeDef *hfdcan, uint32_t ErrorStatusITs)
{
    CAN_name name = NAME_ERROR;
    if (hfdcan == can[1].hfdcan)     name = FDCAN_1;
    if (hfdcan == can[2].hfdcan)     name = FDCAN_2;
    if (hfdcan == can[3].hfdcan)     name = FDCAN_3;
    if (name == NAME_ERROR)
    {
        CAN_record_error(0, -1, -107);
        return;
    }
    if (ErrorStatusITs & FDCAN_IT_BUS_OFF)
    {
        CAN_record_error(name, -1, -10);
    }
}

void CAN_get_status(CAN_name name, int16_t* can_buf)
{
    *can_buf = can[name].status;
}