#include "control_modules.h"
#include "control_state.h"
#include "uart_drv.h"
#include "rc.h"
#include "motor.h"
#include "Flag_State.h"
#include "WS2812.h"
#include "rp_math.h"
#include "tim.h"
#include "rp_config.h"
#include <math.h>

/*      
整机业务核心，根据遥控器和F1反馈
推进大小符、训练、超时复位、计分计时及电机控制，
决定“现在谁亮、转多快、下一步干什么”。


        选择运行模式、颜色
        安排扇叶和组阶段
        统计命中、成绩和时间
        计算电机目标转速
        更新本机显示
        */

int ring_mode = 0;

uint8_t ucSec;
//初始小符模式开始

//保存正弦计算结果
//方向翻转标志
//重置能量机关
float usTms;  //正弦速度时间基准（ms）
float cnt_ms; //超时判断
              // 相位偏移，用于进入大符模式时避免从0开始

//标记 “0 号装甲已击中”
//1 号装甲已击中后“0 号装甲已击中”
//标记 “1 号装甲已击中”
//0号装甲已击中后 “1 号装甲已击中”

//1为正常，0为开启调试

//最大值5，最小值0(大符用)

//最大值5，最小值0
//总环数
uint8_t rings_cnt[10] = {0}; //十次累计环数

//0:未显示 1:显示Time 2:显示Ring
// 当前模式计时(0~99整数秒)
// 大符完成用时(秒)
// 小符完成用时(秒)

//击打完成前储存击打环数

//将秒数转换为0～99的整数，供数字显示使用。

void Device_control(void const *argument)
{
    /* USER CODE BEGIN Device_control */
    PID_struct_init(&pid_spd[0], 12000, 5000, 18.0f, 0.2f, 0.015f);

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
            display_state.display_mode = 0;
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
