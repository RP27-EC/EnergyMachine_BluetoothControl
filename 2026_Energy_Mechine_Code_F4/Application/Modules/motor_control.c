/**
 * @file motor_control.c
 * @brief 电机启停、方向、正弦目标速度与 PID 输出。
 */
#include "motor_control.h"
#include "CAN_receive.h"
#include "Device_control.h"
#include "Motor.h"
#include "control_state.h"
#include "rc.h"
#include "remote_command.h"
#include "rp_config.h"
#include <math.h>
#include <stdlib.h>

MotorState motor_state = {0};
/* 处理启停沿，再选择速度模式、计算速度并驱动电机；随机参数更新时机保持原样。 */
void MotorControl_Step(void)
{
    motor_state.s2_down_now = rc.info->s2;
    if (motor_state.s2_down_last != motor_state.s2_down_now &&
        rc.info->s2 == 2) //只有状态发生变化且进入下位
    {
        motor_state.motor_control = !motor_state.motor_control; //运行／停止翻转

        if (motor_state.motor_control)
            motor_state.change_direction =
                !motor_state.change_direction;              //每次切到运行时 翻转一次方向标志
        motor_state.a_x_1000 = rand() % 265 + 780;          //用rand重新生成
        motor_state.a_x_1 = motor_state.a_x_1000 / 1000.0f; //振幅取0.780～1.044

        motor_state.w_x_1000 = rand() % 116 + 1884;
        motor_state.w_x_1 = motor_state.w_x_1000 / 1000.0f; //角频率取1.884～1.999

        motor_state.b = 2.09f - motor_state.a_x_1;
    }
    motor_state.s2_down_last = motor_state.s2_down_now;

    if (motor_state.motor_control == 0) //不允许运行时发零电流
    {
        MotorSpeedControl_Reset();
        CAN_cmd_motor(0, 0, 0, 0);
    }

    RemoteCommand_SelectSpeedMode();
    const uint8_t is_small = game_state.small_speed && !game_state.big_speed;
    const uint8_t is_big = !game_state.small_speed && game_state.big_speed;

    if (game_state.big_speed == 1 && SW1_UP) //选择大符单／双目标分支
    {
        game_state.dual_target_enabled = 0;
    }
    else
    {
        game_state.dual_target_enabled = 1;
    }

    if (is_big)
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
                    (motor_speed[0].target_rpm / 907.0f - motor_state.b) / motor_state.a_x_1;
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
        motor_speed[0].target_rpm =
            (motor_state.a_x_1 * motor_state.sin_value + motor_state.b) * 907;

        for (int i = 0; i <= 4; i++)
        {
            Board_Order_info[i].Small_or_Big = BIG;
        }
    }

    else if (is_small)
    {
        /* 离开大符模式，允许下一次进入时重新计算相位 */
        motor_state.prev_big_speed = 0;
        motor_speed[0].target_rpm = 950.0f; //目标速度rpm
        for (int i = 0; i <= 4; i++)
        {
            Board_Order_info[i].Small_or_Big = SMALL;
        }
    }

    if (motor_state.motor_control == 1)
    {
        if (motor_state.change_direction)
        {
            motor_speed[0].target_rpm = -motor_speed[0].target_rpm; // 翻转方向
        }
        int16_t current_cmd =
            MotorSpeedControl_CalcCurrent(motor_speed[0].target_rpm, motor_speed[0].measured_rpm);
        CAN_cmd_motor(current_cmd, 0, 0, 0);
    }
}
