//
// Created by 30547 on 2026/11/20.
//

#ifndef EXAM_2_LEARN_MOTOR_H
#define EXAM_2_LEARN_MOTOR_H
#include <stdint.h>
#include "can.h"




#define MAX_GROUP_MEMBER_NUM 4//GM6020_1234的4个
#define MAX_SINGLE_DATA_LENGTH 2//都是两个字节的控制
#define SEND_BUF_LENGTH 8
#define NOT_ONLINE_JUDGE_TIME 100


#define MOTOR_NUM 7
#define GROUP_NUM 4




typedef enum
{
    GM6020_1234_I = 1,
    GM6020_567_I = 2,
    GM6020_1234_V = 3,
    GM6020_567_V = 4,
}Motor_group_name;

typedef enum
{
    Motor_name_0 = 0,
    GM6020_1 = 1,
    GM6020_2 = 2,
    GM6020_3 = 3,
    GM6020_4 = 4,
    GM6020_5 = 5,
    GM6020_6 = 6,
    GM6020_7 = 7,
}Motor_name;


typedef struct
{
    int8_t can_name_use[CAN_NUM + 1];
    uint32_t send_id;
    uint8_t data_length;
    Motor_name group_member[MAX_GROUP_MEMBER_NUM];
    uint8_t group_member_registered_num;

}Motor_group_struct;


typedef struct
{
    //逻辑实现相关
    Motor_group_name group_name;
    CAN_name can_name;
    uint32_t recieve_id;
    p_can_process rx_callback;
    uint8_t data_length;
    uint8_t data_position[MAX_SINGLE_DATA_LENGTH];
    uint8_t order_index;//1:高位在前，2:低位在前
    int32_t upper_limit[GROUP_NUM + 1];
    int32_t lower_limit[GROUP_NUM + 1];


    //返回数据
    uint16_t raw_angle;
    int16_t speed;
    int16_t current_I;
    uint8_t tempreture;

    //状态指示相关
    int16_t status;
    uint32_t time;
    int16_t last_status;//只是为了给离线记录用的
}Motor_struct;


extern int16_t Motor_record[1024];
extern uint32_t Motor_record_tick[1024];
extern int16_t Motor_record_motor[1024];
extern uint16_t Motor_record_head;

void Motor_information_pre_and_init(void);
void Motor_register(Motor_name motor_name, CAN_name can_name, Motor_group_name group_name);
void Motor_writein(Motor_name motor_name, int16_t output);
int Motor_send(Motor_group_name group_name);
void Motor_get_motor_status(Motor_name motor_name, Motor_struct* motor);



// typedef struct
// {
//     CAN_name can_name;
//
//     uint32_t send_id;
//
//     uint8_t data_position_index;
//     // 1:第一第二字节；
//     // 2：3，4字节；
//     // 3：56字节；
//     // 4：78；
//
//     Motor_group_name send_buf_group_index;
//     //此变量为重复信息，创建它只为方便程序
//
//     uint8_t recieve_motor_id;
//
//     Motor_control_mode control_mode;
//
//
//     Motor_name motor_name;
//     uint8_t motor_num;
// }Motor_obj_struct;




















// #define GM6020_filter_goal_id 0x200
// #define GM6020_filter_mask 0x7F0
//
// #define GM6020_MOTOR_NUM 7
//
// typedef struct
// {
//     uint16_t angle;
//     int16_t speed_rpm;
//     int16_t current_raw;
//     uint8_t temperature;
//     uint32_t tick;
//     uint8_t online;
// }GM6020_motor_status;
//
// typedef struct
// {
//     uint16_t filter_goal_id;
//     uint16_t filter_mask;
//
// }motor_set;
//
// extern motor_set GM6020;
//
// typedef enum
// {
//     GM6020_V_control_1234 = 0x1FF,
//     GM6020_V_control_567 = 0x2FF,
//     GM6020_I_control_1234 = 0x1FE,
//     GM6020_I_control_567 = 0x2FE,
// }data_id;
//
// int GM6020_Get_Status(uint8_t motor_id, GM6020_motor_status *output);
// int Motor_Init(CAN_ID can_id, FDCAN_HandleTypeDef *hfdcan, motor_set motor_set);
// int motor_control(CAN_ID can_id, data_id data_id, int16_t data1, int16_t data2, int16_t data3, int16_t data4);


#endif //EXAM_2_LEARN_MOTOR_H
