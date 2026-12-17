//
// Created by 30547 on 2026/11/16.
//

#ifndef EXAM_2_LEARN_CAN_H
#define EXAM_2_LEARN_CAN_H
#include "fdcan.h"


#define CAN_NUM 3


typedef enum
{
    NAME_ERROR = 0,
    FDCAN_1 = 1,
    FDCAN_2 = 2,
    FDCAN_3 = 3,
}CAN_name;

typedef void (*p_can_process)(CAN_name name, uint32_t id, const uint8_t *data, uint8_t length);

typedef struct
{
    FDCAN_HandleTypeDef *hfdcan;
    uint8_t filter_count;
    int16_t status;
    int64_t recieve_id[24];
    p_can_process can_process_callback[24];
    uint8_t id_num;
}CAN_struct;

extern int8_t can_error_record_error;
extern int16_t can_record[1024];
extern uint32_t can_record_tick[1024];
extern int8_t can_record_name[1024];
extern int64_t can_record_id[1024];
extern uint16_t can_record_head ;
extern uint32_t can_error_count[CAN_NUM + 1];

int CAN_init(CAN_name name,  FDCAN_HandleTypeDef *hfdcan);
int CAN_add_filter(CAN_name name, uint16_t filter_goal, uint16_t filter_mask);
int CAN_id_register(CAN_name name, uint32_t id, p_can_process callback);
int CAN_send(CAN_name name, uint32_t message_id, uint8_t *data, uint8_t length);
void CAN_get_status(CAN_name name, int16_t* can_buf);



#endif //EXAM_2_LEARN_CAN_H
