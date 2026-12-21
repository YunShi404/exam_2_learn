//
// Created by 30547 on 2026/11/20.
//
#include "FreeRTOS.h"
#include "motor.h"
#include"can.h"
#include"led.h"
#include"task.h"
#include "freertos_critical.h"

int16_t Motor_record[1024] = {0};
uint32_t Motor_record_tick[1024] = {0};
int16_t Motor_record_motor[1024] = {0};
uint16_t Motor_record_head = 0;

Motor_group_struct Motor_group[GROUP_NUM + 1];
Motor_struct Motor[MOTOR_NUM + 1];

uint8_t send_buf[CAN_NUM + 1][GROUP_NUM + 1][SEND_BUF_LENGTH];

void Motor_record_error(Motor_name motor_name, int16_t error)
{
    UBaseType_t save_status = freertos_enter_critical();

    Motor[motor_name].status = error;
    Motor_record_head++;
    if (Motor_record_head >= 1024)      Motor_record_head = 0;
    Motor_record[Motor_record_head] = error;
    Motor_record_tick[Motor_record_head] = HAL_GetTick();
    Motor_record_motor[Motor_record_head] = motor_name;

    freertos_exit_critical(save_status);
}


void callback_1(CAN_name name, uint32_t id, const uint8_t *data, uint8_t length)//适用于GM6020
{
    Motor_name motor_name = 0;
    if (id >= 0x205 && id <= 0x20B)//--------------------GM6020电机
    {

        motor_name = id - 0x204;

        if (length != 8)
        {
            Motor_record_error(motor_name, -3);
            return;
        }
        Motor[motor_name].time = HAL_GetTick();
        Motor[motor_name].status = 1;
        Motor[motor_name].last_status = 1;


        UBaseType_t save_status = freertos_enter_critical();
        {
            Motor[motor_name].raw_angle = data[0] << 8 | data[1];
            Motor[motor_name].speed = data[2] << 8 | data[3];
            Motor[motor_name].current_I = data[4] << 8 | data[5];
            Motor[motor_name].tempreture = data[6];
        }
        freertos_exit_critical(save_status);
    }
}

void Motor_information_pre_and_init(void)
{
    //初始化（全局）
    for (uint8_t i = 1; i <= GROUP_NUM; i++)
    {
        for (uint8_t j = 0; j <= CAN_NUM; j++)
        {
            Motor_group[i].can_name_use[j] = 0;
        }
        for (uint8_t j = 0; j < MAX_GROUP_MEMBER_NUM; j++)
        {
            Motor_group[i].group_member[j] = 0;
        }
        Motor_group[i].group_member_registered_num = 0;
    }
    for (uint8_t i = 1; i <= MOTOR_NUM; i++)
    {
        Motor[i].status = 1;
        Motor[i].last_status = 1;
        Motor[i].time = HAL_GetTick();
    }
    //发送id
    Motor_group[GM6020_1234_I].send_id = 0x1FE;
    Motor_group[GM6020_1234_V].send_id = 0x1FF;
    Motor_group[GM6020_567_I].send_id = 0x2FE;
    Motor_group[GM6020_567_V].send_id = 0x2FF;
    //组数据长度
    Motor_group[GM6020_1234_I].data_length = 8;
    Motor_group[GM6020_1234_V].data_length = 8;
    Motor_group[GM6020_567_I].data_length = 8;
    Motor_group[GM6020_567_V].data_length = 8;
    //输出取值范围
    Motor[GM6020_1].upper_limit[GM6020_1234_I] = 16384;
    Motor[GM6020_1].lower_limit[GM6020_1234_I] = -16384;
    Motor[GM6020_2].upper_limit[GM6020_1234_I] = 16384;
    Motor[GM6020_2].lower_limit[GM6020_1234_I] = -16384;
    Motor[GM6020_3].upper_limit[GM6020_1234_I] = 16384;
    Motor[GM6020_3].lower_limit[GM6020_1234_I] = -16384;
    Motor[GM6020_4].upper_limit[GM6020_1234_I] = 16384;
    Motor[GM6020_4].lower_limit[GM6020_1234_I] = -16384;
    Motor[GM6020_5].upper_limit[GM6020_567_I] = 16384;
    Motor[GM6020_5].lower_limit[GM6020_567_I] = -16384;
    Motor[GM6020_6].upper_limit[GM6020_567_I] = 16384;
    Motor[GM6020_6].lower_limit[GM6020_567_I] = -16384;
    Motor[GM6020_7].upper_limit[GM6020_567_I] = 16384;
    Motor[GM6020_7].lower_limit[GM6020_567_I] = -16384;
    Motor[GM6020_1].upper_limit[GM6020_1234_V] = 25000;
    Motor[GM6020_1].lower_limit[GM6020_1234_V] = -25000;
    Motor[GM6020_2].upper_limit[GM6020_1234_V] = 25000;
    Motor[GM6020_2].lower_limit[GM6020_1234_V] = -25000;
    Motor[GM6020_3].upper_limit[GM6020_1234_V] = 25000;
    Motor[GM6020_3].lower_limit[GM6020_1234_V] = -25000;
    Motor[GM6020_4].upper_limit[GM6020_1234_V] = 25000;
    Motor[GM6020_4].lower_limit[GM6020_1234_V] = -25000;
    Motor[GM6020_5].upper_limit[GM6020_567_V] = 25000;
    Motor[GM6020_5].lower_limit[GM6020_567_V] = -25000;
    Motor[GM6020_6].upper_limit[GM6020_567_V] = 25000;
    Motor[GM6020_6].lower_limit[GM6020_567_V] = -25000;
    Motor[GM6020_7].upper_limit[GM6020_567_V] = 25000;
    Motor[GM6020_7].lower_limit[GM6020_567_V] = -25000;
    //单电机控制字节数
    Motor[GM6020_1].data_length = 2;
    Motor[GM6020_2].data_length = 2;
    Motor[GM6020_3].data_length = 2;
    Motor[GM6020_4].data_length = 2;
    Motor[GM6020_5].data_length = 2;
    Motor[GM6020_6].data_length = 2;
    Motor[GM6020_7].data_length = 2;
    //电机控制字节位置（请按由前到后的顺序写！）
    Motor[GM6020_1].data_position[0] = 0;
    Motor[GM6020_1].data_position[1] = 1;
    Motor[GM6020_2].data_position[0] = 2;
    Motor[GM6020_2].data_position[1] = 3;
    Motor[GM6020_3].data_position[0] = 4;
    Motor[GM6020_3].data_position[1] = 5;
    Motor[GM6020_4].data_position[0] = 6;
    Motor[GM6020_4].data_position[1] = 7;
    Motor[GM6020_5].data_position[0] = 0;
    Motor[GM6020_5].data_position[1] = 1;
    Motor[GM6020_6].data_position[0] = 2;
    Motor[GM6020_6].data_position[1] = 3;
    Motor[GM6020_7].data_position[0] = 4;
    Motor[GM6020_7].data_position[1] = 5;
    //高低字节在发送数组中的顺序   1.高位在前；2.低位在前
    Motor[GM6020_1].order_index = 1;
    Motor[GM6020_2].order_index = 1;
    Motor[GM6020_3].order_index = 1;
    Motor[GM6020_4].order_index = 1;
    Motor[GM6020_5].order_index = 1;
    Motor[GM6020_6].order_index = 1;
    Motor[GM6020_7].order_index = 1;
    //接收id
    Motor[GM6020_1].recieve_id = 0x205;
    Motor[GM6020_2].recieve_id = 0x206;
    Motor[GM6020_3].recieve_id = 0x207;
    Motor[GM6020_4].recieve_id = 0x208;
    Motor[GM6020_5].recieve_id = 0x209;
    Motor[GM6020_6].recieve_id = 0x20A;
    Motor[GM6020_7].recieve_id = 0x20B;
    //接收处理函数
    Motor[GM6020_1].rx_callback = callback_1;
    Motor[GM6020_2].rx_callback = callback_1;
    Motor[GM6020_3].rx_callback = callback_1;
    Motor[GM6020_4].rx_callback = callback_1;
    Motor[GM6020_5].rx_callback = callback_1;
    Motor[GM6020_6].rx_callback = callback_1;
    Motor[GM6020_7].rx_callback = callback_1;

}

void Motor_register(Motor_name motor_name, CAN_name can_name, Motor_group_name group_name)
{
    //电机与电机组对应安全检测：待添加
    Motor[motor_name].can_name = can_name;
    Motor[motor_name].group_name = group_name;
    Motor_group[group_name].can_name_use[can_name] = 1;
    Motor_group[group_name].group_member[Motor_group[group_name].group_member_registered_num++] = motor_name;
    CAN_id_register(can_name, Motor[motor_name].recieve_id, Motor[motor_name].rx_callback);
}

void Motor_writein(Motor_name motor_name, int16_t output)
{
    if (output > Motor[motor_name].upper_limit[Motor[motor_name].group_name])
    {
        output = Motor[motor_name].upper_limit[Motor[motor_name].group_name];
        Motor_record_error(motor_name, -4);
    }
    if (output < Motor[motor_name].lower_limit[Motor[motor_name].group_name])
    {
        output = Motor[motor_name].lower_limit[Motor[motor_name].group_name];
        Motor_record_error(motor_name, -4);
    }

    uint16_t output_middle = (uint16_t)output;
    if (Motor[motor_name].order_index == 1)
    {
        for (uint8_t i = 0; i < Motor[motor_name].data_length; i++)
        {
            send_buf[Motor[motor_name].can_name][Motor[motor_name].group_name][Motor[motor_name].data_position[i]] = output_middle >> 8 * (Motor[motor_name].data_length - i - 1);
        }
    }
    if (Motor[motor_name].order_index == 2)
    {
        for (uint8_t i = 0; i < Motor[motor_name].data_length; i++)
        {
            send_buf[Motor[motor_name].can_name][Motor[motor_name].group_name][Motor[motor_name].data_position[i]] = output_middle >> 8 * i;
        }
    }
}

int Motor_send(Motor_group_name group_name)
{
    uint8_t back = 1;
    UBaseType_t save_status = freertos_enter_critical();//临界区保护status
    {
        for (uint8_t j = 0; j < MAX_GROUP_MEMBER_NUM; j++)//轮询此group的成员判断是否掉线
        {
            if (Motor_group[group_name].group_member[j] == Motor_name_0)     continue;
            if (HAL_GetTick() - Motor[Motor_group[group_name].group_member[j]].time > NOT_ONLINE_JUDGE_TIME)
            {
                Motor_writein(Motor_group[group_name].group_member[j], 0);
                Motor[Motor_group[group_name].group_member[j]].status = -1;
                if (Motor[Motor_group[group_name].group_member[j]].last_status == 1)
                {
                    Motor_record_error(Motor_group[group_name].group_member[j], -1);
                }
                Motor[Motor_group[group_name].group_member[j]].last_status = -1;
            }
        }
    }
    freertos_exit_critical(save_status);
    for (uint8_t i = 1; i <= CAN_NUM; i++)//轮询此group都在哪些CAN上有
    {
        if (Motor_group[group_name].can_name_use[i] == 1)
        {
            if (CAN_send(i, Motor_group[group_name].send_id, send_buf[i][group_name], Motor_group[group_name].data_length) != 1)
            {
                Motor_record_error(0, -2);
                back = -2;
            }
        }
    }
    return back;
}


void Motor_get_motor_status(Motor_name motor_name, Motor_struct* motor)
{
    UBaseType_t save_status = freertos_enter_critical();
    {
        *motor = Motor[motor_name];
    }
    freertos_exit_critical(save_status);
}





















//分割线------------------------------------------------------------------------------------------------------------------




















// Motor_obj_struct Motor_information[MOTOR_MODEL_NUM + 1];
// Motor_obj_struct Motor[MOTOR_NUM];
//
// uint8_t motor_num = 0;
// uint8_t send_buf[CAN_NUM + 1][GROUP_NUM + 1][64] = {0};
//
// int Motor_Init(void)
// {
//
//
//     Motor_information[GM6020_1].send_buf_group_index = GM6020_1234;
//     Motor_information[GM6020_1].data_position_index = 1;
//
//     Motor_information[GM6020_2].send_buf_group_index = GM6020_1234;
//     Motor_information[GM6020_2].data_position_index = 2;
//
//     Motor_information[GM6020_3].send_buf_group_index = GM6020_1234;
//     Motor_information[GM6020_3].data_position_index = 3;
//
//     Motor_information[GM6020_4_I].send_buf_group_index = GM6020_1234;
//     Motor_information[GM6020_4_I].data_position_index = 4;
//
//
//     Motor_information[GM6020_5].send_buf_group_index = GM6020_567;
//     Motor_information[GM6020_5].data_position_index = 1;
//
//     Motor_information[GM6020_6_I].send_buf_group_index = GM6020_567;
//     Motor_information[GM6020_6_I].data_position_index = 2;
//
//     Motor_information[GM6020_7_I].send_buf_group_index = GM6020_567;
//     Motor_information[GM6020_7_I].data_position_index = 3;
//
// }


// int Motor_register(Motor_name Motor_name, CAN_name can_name, Motor_control_mode mode)
// {
//     if (motor_num == MOTOR_NUM)
//     {
//         //电机数量超限
//     }
//     // if (can_name == FDCAN_1)   CAN_init(&hfdcan1);//main中已将三路CAN全部初始化
//     // if (can_name == FDCAN_2)   CAN_init(&hfdcan2);
//     // if (can_name == FDCAN_3)   CAN_init(&hfdcan3);
//
//     Motor[motor_num].motor_name = Motor_name;
//     Motor[motor_num].motor_num = motor_num;
//     Motor[motor_num].can_name = can_name;
//     Motor[motor_num].control_mode = mode;
//     Motor[motor_num].send_id = Motor_information[Motor_name].send_id;
//     Motor[motor_num].send_buf_group_index = Motor_information[Motor_name].send_buf_group_index;
//     Motor[motor_num].data_position_index = Motor_information[Motor_name].data_position_index;
//     motor_num++;
//     return motor_num - 1;
// }

// int Motor_write_in(uint8_t motor_name, int16_t output)
// {
//     if (Motor[motor_name].data_position_index == 1)
//     {
//         send_buf[Motor[motor_name].can_name][Motor[motor_name].send_buf_group_index][1] = output;
//         send_buf[Motor[motor_name].can_name][Motor[motor_name].send_buf_group_index][0] = output >> 8;
//     }
//     if (Motor[motor_name].data_position_index == 2)
//     {
//         send_buf[Motor[motor_name].can_name][Motor[motor_name].send_buf_group_index][3] = output;
//         send_buf[Motor[motor_name].can_name][Motor[motor_name].send_buf_group_index][2] = output >> 8;
//     }
//     if (Motor[motor_name].data_position_index == 3)
//     {
//         send_buf[Motor[motor_name].can_name][Motor[motor_name].send_buf_group_index][5] = output;
//         send_buf[Motor[motor_name].can_name][Motor[motor_name].send_buf_group_index][4] = output >> 8;
//     }
//     if (Motor[motor_name].data_position_index == 4)
//     {
//         send_buf[Motor[motor_name].can_name][Motor[motor_name].send_buf_group_index][7] = output;
//         send_buf[Motor[motor_name].can_name][Motor[motor_name].send_buf_group_index][6] = output >> 8;
//     }
// }

// int Motor_send(Motor_group_name group)
// {
//
// }
















//分割线------------------------------------------------------------------------------------------------------------------












//
// static GM6020_motor_status motor_status_GM6020[GM6020_MOTOR_NUM + 1];
//
// motor_set GM6020 = {0x200, 0x7F0};
//
// GM6020_motor_status error = {1,2,3,4};
//
// void can_recieve_motor(uint16_t id, const uint8_t *data, uint8_t length)
// {
//     if (id >= 0x205 && id <= 0x20B)
//     {
//         motor_status_GM6020[id - 0x204].angle = data[0] << 8 | data[1];
//         motor_status_GM6020[id - 0x204].speed_rpm = data[2] << 8 | data[3];
//         motor_status_GM6020[id - 0x204].current_raw = data[4] << 8 | data[5];
//         motor_status_GM6020[id - 0x204].temperature = data[6];
//         motor_status_GM6020[id - 0x204].tick = HAL_GetTick();
//     }
//
//
//     // if (id == 0x205)
//     // {
//     //     motor_status_GM6020[1].angle = data[0] << 8 | data[1];
//     //     motor_status_GM6020[1].speed_rpm = data[2] << 8 | data[3];
//     //     motor_status_GM6020[1].current_raw = data[4] << 8 | data[5];
//     //     motor_status_GM6020[1].temperature = data[6];
//     // }
//     // if (id == 0x206)
//     // {
//     //     motor_status_GM6020[2].angle = data[0] << 8 | data[1];
//     //     motor_status_GM6020[2].speed_rpm = data[2] << 8 | data[3];
//     //     motor_status_GM6020[2].current_raw = data[4] << 8 | data[5];
//     //     motor_status_GM6020[2].temperature = data[6];
//     // }
//     // if (id == 0x207)
//     // {
//     //     motor_status_GM6020[3].angle = data[0] << 8 | data[1];
//     //     motor_status_GM6020[3].speed_rpm = data[2] << 8 | data[3];
//     //     motor_status_GM6020[3].current_raw = data[4] << 8 | data[5];
//     //     motor_status_GM6020[3].temperature = data[6];
//     // }
//     // if (id == 0x208)
//     // {
//     //     motor_status_GM6020[4].angle = data[0] << 8 | data[1];
//     //     motor_status_GM6020[4].speed_rpm = data[2] << 8 | data[3];
//     //     motor_status_GM6020[4].current_raw = data[4] << 8 | data[5];
//     //     motor_status_GM6020[4].temperature = data[6];
//     // }
// }
//
// int GM6020_Get_Status(uint8_t motor_id, GM6020_motor_status *output)
// {
//     if (motor_id < 1 || motor_id > GM6020_MOTOR_NUM || output == NULL)
//     {
//         LED(200,0,200);//aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa
//         return -1;
//     }
//     else
//     {
//         if (HAL_GetTick() - motor_status_GM6020[motor_id].tick <= 100)
//         {
//             motor_status_GM6020[motor_id].online = 1;
//             UBaseType_t save_status;
//
//             save_status = freertos_enter_critical();
//             *output = motor_status_GM6020[motor_id];
//             freertos_exit_critical(save_status);
//             return 1;
//         }
//         else
//         {
//             *output = error;
//             motor_status_GM6020[motor_id].online = 0;
//             LED(200,0,200);
//             return -2;
//         }
//     }
// }
//
//
//
// int Motor_Init(CAN_ID can_id, FDCAN_HandleTypeDef *hfdcan, motor_set motor_set)
// {
//     int sign = CAN_Init_A(can_id, hfdcan, motor_set.filter_goal_id, motor_set.filter_mask, can_recieve_motor);
//     if (sign != 1)
//     {
//         LED(200,0,200);//aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa
//     }
//     return sign;
// }
//
//
//
// int motor_control(CAN_ID can_id, data_id data_id, int16_t data1, int16_t data2, int16_t data3, int16_t data4)
// {
//     if (data_id == GM6020_V_control_1234 || data_id == GM6020_V_control_567)
//     {
//         if (data1 <= 25000 && data2 <= 25000 && data3 <= 25000 && data4 <= 25000 && data1 >= -25000 && data2 >= -25000 && data3 >= -25000 && data4 >= -25000)
//         {
//             uint8_t control_data[8];
//             control_data[0] = data1 >> 8;
//             control_data[1] = data1;
//             control_data[2] = data2 >> 8;
//             control_data[3] = data2;
//             control_data[4] = data3 >> 8;
//             control_data[5] = data3;
//             control_data[6] = data4 >> 8;
//             control_data[7] = data4;
//             int sign = CAN_Transmit_classic(data_id, control_data, 8, can_id);
//             if (sign != 1)
//             {
//                 LED(200,0,200);//aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa
//                 return sign - 10;
//             }
//             return 1;
//         }
//         else
//         {
//             LED(200,0,200);//aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa
//             return -1;
//         }
//     }
//
//     if (data_id == GM6020_I_control_1234 || data_id == GM6020_I_control_567)
//     {
//         if (data1 <= 16384 && data2 <= 16384 && data3 <= 16384 && data4 <= 16384 && data1 >= -16384 && data2 >= -16384 && data3 >= -16384 && data4 >= -16384)
//         {
//             uint8_t control_data[8];
//             control_data[0] = data1 >> 8;
//             control_data[1] = data1;
//             control_data[2] = data2 >> 8;
//             control_data[3] = data2;
//             control_data[4] = data3 >> 8;
//             control_data[5] = data3;
//             control_data[6] = data4 >> 8;
//             control_data[7] = data4;
//             int sign = CAN_Transmit_classic(data_id, control_data, 8, can_id);
//             if (sign != 1)
//             {
//                 LED(200,0,200);//aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa
//                 return sign - 20;
//             }
//             return 1;
//         }
//         else
//         {
//             LED(200,0,200);//aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa
//             return -2;
//         }
//     }
//     return -3;
// }
