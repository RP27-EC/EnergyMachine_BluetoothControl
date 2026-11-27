/**
 * @file Device_control.c
 * @brief 业务任务入口，按原顺序处理游戏、电机、遥控与显示。
 */
#include "energy_game.h"
#include "motor_control.h"
#include "remote_command.h"
#include "score_display.h"
#include "control_modules.h"

/* 默认 RTOS 任务每轮递增的共享时钟，沿用原实现，不是硬件精确毫秒计时。 */
float usTms;
float cnt_ms;
int ring_mode = 0;

void Device_control(void const *argument)
{
    /* USER CODE BEGIN Device_control */
    // 原初始化参数留档，旧版的 Kd 未参与计算。
    // PID_struct_init(&pid_spd[0], 12000, 5000, 18.0f, 0.2f, 0.015f);
    MotorSpeedControl_Init();

    Random_Number_Generate(); //打乱五片扇叶的顺序
    uint32_t last_time_tick = HAL_GetTick();
    /* Infinite loop */
    for (;;)
    {
        uint32_t now_time_tick = HAL_GetTick();
        float dt_s = (now_time_tick - last_time_tick) / 1000.0f; //ms转为s
        last_time_tick = now_time_tick; //计算这一轮实际间隔，单位秒，后面用于成绩计时

        rc_sensor_heart_beat(&rc);

        //=========离线处理
        if (RC_OFFLINE)
        {
            MotorSpeedControl_Reset();
            CAN_cmd_motor(0, 0, 0, 0);

            game_state.small_speed = 1; //初始选择小符
            game_state.big_speed = 0;

            for (int i = 0; i <= 4; i++)
            {
                Board_Order_info[i].Board_Work = OFF;
            }
            game_state.fix_flag = 0;
            game_state.hit_group_cnt = 0;
            display_state.Time = 0;
            display_state.last_time = 0;
            display_state.last_ring = 0;
            display_state.Time_big = 0.0f;
            display_state.Time_small = 0.0f;
            display_state.big_time_running = 0;
            display_state.big_time_done = 0;
            display_state.small_time_running = 0;
            display_state.small_time_done = 0;
            display_state.last_hit_ring = 0;
        }

        //=========在线处理
        if (RC_ONLINE)
        {
            //设置颜色
            // 顺序影响本轮使用旧设置还是新设置，提取模块后仍保持原次序。
            EnergyGame_Step();

            MotorControl_Step();

            RemoteCommand_UpdateMode();

            /*################light_begin####################*/
            ScoreDisplay_Step(dt_s);
            /*####################light_end################*/
        }
        osDelay(5);
    }
    /* USER CODE END Device_control */
}
