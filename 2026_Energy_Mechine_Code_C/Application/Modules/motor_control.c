/**
 * @file motor_control.c
 * @brief 电机启停、方向、正弦目标速度与 PID 输出。
 * @detailsMotorControl_Step() 算目标转速。
 *  小符给固定的 950 rpm。大符按正弦曲线算每轮的目标转速
 */
#include "motor_control.h"
#include "CAN_receive.h"
#include "Device_control.h"
#include "Motor.h"
#include "control_state.h"
#include "rp_config.h"
#include <math.h>
#include <stdlib.h>

MotorState motor_state = {0};

void MotorControl_Start(void)
{
    motor_state.a_x_1 = (rand() % 265 + 780) / 1000.0f;
    motor_state.w_x_1 = (rand() % 116 + 1884) / 1000.0f;
    motor_state.b = 2.09f - motor_state.a_x_1;
    motor_state.prev_big_speed = 0;
    motor_state.motor_control = 1;
}

void MotorControl_Stop(void)
{
    motor_state.motor_control = 0;
    motor_state.prev_big_speed = 0;
    motor_speed[0].target_rpm = 0.0f;
    MotorSpeedControl_Reset();
    CAN_cmd_motor(0, 0, 0, 0);
}

void MotorControl_Step(void)
{
    if (!motor_state.motor_control)
    {
        CAN_cmd_motor(0, 0, 0, 0);
        return;
    }

    float target_rpm = 0.0f;

    //===================大符速度计算========================
    if (game_state.is_big)
    {
        /* 切入大符时，用此前保存的目标转速反算初始相位，让正弦曲线尽量衔接。 */
        if (!motor_state.prev_big_speed)
        {
            if (fabsf(motor_state.a_x_1) < 1e-6f)
            {
                motor_state.sin_phase = 0.0f; //初始幅度接近0，相位偏移直接为0
            }
            else
            {
                float tmp =
                    (fabsf(motor_speed[0].target_rpm) / 907.0f - motor_state.b) / motor_state.a_x_1;
                if (tmp > 1.0f)
                    tmp = 1.0f;
                else if (tmp < -1.0f)
                    tmp = -1.0f;

                motor_state.sin_phase = asinf(tmp) - motor_state.w_x_1 * usTms / 1000.0f; //反解相位
            }
            motor_state.prev_big_speed = 1; //避免每轮重复计算相位
        }

        motor_state.sin_value = sin(motor_state.w_x_1 * usTms / 1000.0f + motor_state.sin_phase);
        // 曲线值换算为 PID 使用的目标转速，单位 rpm。
        target_rpm =
            (motor_state.a_x_1 * motor_state.sin_value + motor_state.b) * 907;

        for (int i = 0; i <= 4; i++)
        {
            Board_Order_info[i].Small_or_Big = BIG;
        }
    }

    //===================小符速度计算========================
    else if (game_state.is_small)
    {
        /* 离开大符模式，允许下一次进入时重新计算相位 */
        motor_state.prev_big_speed = 0;
        target_rpm = 950.0f; //目标速度rpm
        for (int i = 0; i <= 4; i++)
        {
            Board_Order_info[i].Small_or_Big = SMALL;
        }
    }

    //===================电机 PID 计算与输出========================
    if (motor_state.change_direction)
        target_rpm = -target_rpm;

    motor_speed[0].target_rpm = target_rpm;
    int16_t current_cmd = MotorSpeedControl_CalcCurrent(target_rpm, motor_speed[0].measured_rpm);
    CAN_cmd_motor(current_cmd, 0, 0, 0);
}
