//
// Created by 30547 on 2026/11/21.
//

#ifndef EXAM_2_LEARN_REMOTE_H
#define EXAM_2_LEARN_REMOTE_H

#include <stdint.h>

#define BUFFER_SIZE 36

typedef struct
{
    int16_t ch0;
    int16_t ch1;
    int16_t ch2;
    int16_t ch3;

    uint8_t sw1;
    uint8_t sw2;

    uint8_t online;
    int16_t last_online;//仅用于辅助离线状态的记录

    int16_t status;
}remote_data_type;

extern int16_t remote_record[1024];
extern uint32_t remote_record_tick[1024];
extern uint16_t remote_record_head;

void Remote_rx(uint8_t *data, uint16_t length);
int Get_Remote_data(remote_data_type *get_struct);
#endif //EXAM_2_LEARN_REMOTE_H
