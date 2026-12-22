//
// Created by 30547 on 2026/11/22.
//

#include "pid.h"

#include <math.h>
#include <stddef.h>



int PID_Init(PID_member *pid, float p, float i, float d, double integral_limit, double output_limit)
{
    if (pid == NULL ||!isfinite(p) || !isfinite(i) || !isfinite(d) ||!isfinite(integral_limit) || integral_limit < 0.0 ||!isfinite(output_limit) || output_limit < 0.0)
    {
        return -1;
    }

    pid->p = p;
    pid->i = i;
    pid->d = d;

    pid->integral = 0.0;
    pid->last_error = 0;
    pid->error = 0.0;
    pid->vary_speed = 0.0f;
    pid->last_vary_speed = 0;

    pid->integral_limit = integral_limit;
    pid->output_limit = output_limit;

    pid->initialized = 0;
    return 1;
}

int PID_Reset(PID_member *pid)
{
    if (pid == NULL)
    {
        return -1;
    }

    pid->integral = 0.0;
    pid->last_error = 0;
    pid->error = 0.0;
    pid->vary_speed = 0.0f;
    pid->last_vary_speed = 0;

    pid->initialized = 0;
    return 1;
}


double PID(PID_member *pid, double goal, double real, float dt)
{
    if (pid == NULL || dt <= 0 || !isfinite(dt))
    {
        //LED(200,0,200);//aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa
        return 0;
    }



    pid->error = goal - real;

    pid->integral =pid->integral + pid->error * dt;

    if (pid->integral > pid->integral_limit)
    {
        pid->integral = pid->integral_limit;
    }

    if (pid->integral < -pid->integral_limit)
    {
        pid->integral = -pid->integral_limit;
    }



    if (pid->initialized == 0)
    {
        pid->vary_speed = 0.0f;
        pid->initialized = 1;
    }
    else
    {
        pid->vary_speed = (pid->error - pid->last_error) / dt;
        pid->vary_speed = 0.25f * pid->vary_speed + 0.75f * pid->last_vary_speed;//微分滤波
    }

    double output = pid->p * pid->error + pid->i * pid->integral + pid->d * pid->vary_speed;

    if (output > pid->output_limit)
    {
        output = pid->output_limit;
    }

    if (output < -pid->output_limit)
    {
        output = -pid->output_limit;
    }

    pid->last_error = pid->error;
    pid->last_vary_speed = pid->vary_speed;

    return output;
}
