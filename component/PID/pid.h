//
// Created by 30547 on 2026/11/22.
//

#ifndef EXAM_2_LEARN_PID_H
#define EXAM_2_LEARN_PID_H
#include <stdint.h>

typedef struct
{

    float p;
    float i;
    float d;

    double integral;
    double last_error;
    double error;
    float vary_speed;
    float last_vary_speed;
    uint8_t initialized;//解决第一次微分冲击

    double integral_limit;
    double output_limit;
} PID_member;

int PID_Init(PID_member *pid, float p, float i, float d, double integral_limit, double output_limit);
int PID_Reset(PID_member *pid);
double PID(PID_member *pid, double goal, double real, float dt);

#endif //EXAM_2_LEARN_PID_H
