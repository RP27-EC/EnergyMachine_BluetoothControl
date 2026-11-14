#include "Device_control.h"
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

#define MODE_SINGLE_SCORE 4

#define all_ring 0  //左上
#define most_ring 1 //左下
#define few_ring 2  //右下
int ring_mode = all_ring;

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
MotorState motor_state = {0, 0, 0, 0, 0, 0, 0.0f, 0, 0, 0, 0, 0, 0};
DisplayState display_state = {0, 0, 0, 0, 0.0f, 0.0f, 0, 0, 0, 0, 0};
GameState game_state = {0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0};

static uint8_t time_to_u8_0_99(float t_s)
{
    int32_t t = (int32_t)(t_s + 0.5f); //四舍五入
    if (t < 0)
        t = 0;
    if (t > 99)
        t = 99;
    return (uint8_t)t;
}

//将一个非负数限制到99以内，避免超出两位数字范围。
static uint8_t u8_limit_0_99(uint16_t v)
{
    if (v > 99)
        v = 99;
    return (uint8_t)v;
}

//清理大小符计时和部分显示状态，并显示“0000”。
static void reset_mode_time_state(void)
{
    display_state.Time = 0;
    display_state.last_time = 0;
    display_state.display_mode = 0;
    display_state.Time_big = 0.0f;
    display_state.Time_small = 0.0f;
    display_state.big_time_running = 0;
    display_state.big_time_done = 0;
    display_state.small_time_running = 0;
    display_state.small_time_done = 0;
    display_state.last_hit_ring = 0;
    WS_ShowNum_TimeRing(0, 0, NUM_RED, NUM_GREEN, NUM_BLUE);
}

//================主入口========持续读取状态，执行扇叶切换、计分、复位、电机控制和显示更新。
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
            for (int i = 0; i <= 4; i++)
            {
                Board_Order_info[i].Set_Color = game_state.color;
                Board_Order_info[numbers[i]].enable_ready = OFF;
            }

            //===================大符状态，且选择单目标处理=================
            if (!game_state.small_speed && game_state.big_speed && game_state.test_yes_3 == 0)
            {
                //目标尚未处理，且还没完成五组，就打开当前随机目标。
                if (!game_state.number0_time_reset && !game_state.number0_time_reset_ &&
                    game_state.hit_group_cnt < 5)
                {
                    Board_Order_info[numbers[0]].Board_Work = ON;
                }

                if (!game_state.fix_flag) //非弹道测试模式下,激活超时处理
                {
                    if (game_state.hit_group_cnt < 5) //未完成五组
                    {
                        //待激活灯臂没有任何一片在2.5s被击打，那么重置
                        if (cnt_ms >= 2400 && Board_Order_info[numbers[0]].Board_Work)
                        {
                            game_state.reflash_cnt++;
                            game_state.Total_ring_number = 0;
                            Board_Order_info[numbers[0]].Board_Work = OFF;
                            if (game_state.reflash_cnt >= 40)
                            {
                                Random_Number_Generate();
                                game_state.reflash_cnt = 0;
                                game_state.hit_group_cnt = 0;
                                cnt_ms = 0;
                                game_state.successed_time = 0;
                                display_state.display_mode = 0;
                            }
                        }
                    }
                }

                if (game_state.hit_group_cnt <= 5)
                {
                    for (int i = 0; i <= 4; i++)
                    {
                        Board_Order_info[i].Big_group_number =
                            game_state.hit_group_cnt + 1; //完成0组显示阶段1，完成5组显示阶段6
                    }
                    //如果0号装甲第一次激活,立刻变成不可激活状态,计时刷新，并且不再进入该函数
                    if (Big_Fu_info[numbers[0]].Hit_LED_state && !game_state.one_group_finished)
                    {
                        if (game_state.number0_time_reset == 0)
                        {
                            cnt_ms = 0;
                            game_state.reflash_cnt = 0;
                            Board_Order_info[numbers[0]].Board_Work = OFF;
                            game_state.one_group_finished = 1;
                            game_state.number0_time_reset = 1; //here
                        }
                    }

                    if (game_state.number0_time_reset)
                    {
                        game_state
                            .reflash_cnt++; //累计等待计数，达到60(300ms)且目标已关闭时 保存本组成绩、选择下一目标、完成组数加1、成功目标数加1
                        game_state.one_group_finished = 0;
                        if (game_state.reflash_cnt >= 60 &&
                            !Board_Order_info[numbers[0]].Board_Work)
                        {
                            game_state.First_Ring_number = Big_Fu_info[numbers[0]].Ring_number;
                            game_state.Second_Ring_number = 0;
                            Random_Number_Generate();
                            game_state.number0_time_reset = 0;
                            game_state.number0_time_reset_ = 0;
                            game_state.hit_group_cnt++;
                            game_state.reflash_cnt = 0;
                            game_state.successed_time++;
                        }
                    }

                    //发现刚完成新组时
                    if (game_state.hit_group_cnt != game_state.last_hit_group_cnt)
                    {
                        game_state.Total_ring_number +=
                            (game_state.First_Ring_number + game_state.Second_Ring_number);
                        game_state.First_Ring_number = 0; //只累加一次这组成绩
                        game_state.Second_Ring_number = 0;
                    }
                    game_state.last_hit_group_cnt = game_state.hit_group_cnt;
                }
                //计算大符平均环数
                if (game_state.hit_group_cnt == 5)
                {
                    for (int i = 0; i <= 4; i++)
                    {
                        Board_Order_info[i].Total_ring_number =
                            game_state.Total_ring_number * 10 / game_state.successed_time;
                    }
                }
            }

            //===================大符模式 大符双目标分支===================
            if (!game_state.small_speed && game_state.big_speed && game_state.test_yes_3 == 1)
            {
                //打开两个目标
                if (!game_state.number0_time_reset && !game_state.number0_time_reset_ &&
                    game_state.hit_group_cnt < 5)
                {
                    Board_Order_info[numbers[0]].Board_Work = ON;
                }
                if (!game_state.number1_time_reset && !game_state.number1_time_reset_ &&
                    game_state.hit_group_cnt < 5)
                {
                    Board_Order_info[numbers[1]].Board_Work = ON;
                }

                if (!game_state.fix_flag) //非弹道测试模式下,激活超时处理
                {
                    if (game_state.hit_group_cnt < 5)
                    {
                        //2片待激活灯臂没有任何一片在2.5s被击打，那么重置
                        if (cnt_ms >= 2500 && Board_Order_info[numbers[0]].Board_Work &&
                            Board_Order_info[numbers[1]].Board_Work)
                        {
                            game_state.reflash_cnt++;
                            game_state.Total_ring_number = 0;
                            Board_Order_info[numbers[0]].Board_Work = OFF;
                            Board_Order_info[numbers[1]].Board_Work = OFF;
                            if (game_state.reflash_cnt >= 40)
                            {
                                Random_Number_Generate();
                                game_state.reflash_cnt = 0;
                                game_state.hit_group_cnt = 0;
                                cnt_ms = 0;
                                game_state.successed_time = 0;
                                display_state.display_mode = 0;
                            }
                        }
                        //2片待激活灯臂有任何一片在2.5s被击打，被击中的灯臂立刻变成不可激活状态，
                        //同时，计时刷新，在1s内没有成功激活第二片灯臂，那么直接进入下一组激活状态,计时刷新，击打组计数+1,未激活第二片计数+1
                        if ((!Board_Order_info[numbers[0]].Board_Work &&
                             Board_Order_info[numbers[1]].Board_Work) ||
                            (Board_Order_info[numbers[0]].Board_Work &&
                             !Board_Order_info[numbers[1]].Board_Work))
                        {
                            if (cnt_ms >= 1000)
                            {
                                game_state.reflash_cnt = 0;

                                Board_Order_info[numbers[0]].Board_Work = OFF;
                                Board_Order_info[numbers[1]].Board_Work = OFF;
                                game_state.number0_time_reset = 0;
                                game_state.number1_time_reset = 0;
                                game_state.number2_time_reset = 0;
                                game_state.number0_time_reset_ = 0;
                                game_state.number1_time_reset_ = 0;
                                while (game_state.reflash_cnt <= 20)
                                {
                                    game_state.reflash_cnt++;
                                }
                                if (game_state.reflash_cnt >= 20)
                                {
                                    cnt_ms = 0;
                                    game_state.First_Ring_number =
                                        Big_Fu_info[numbers[0]].Ring_number;
                                    game_state.Second_Ring_number = 0;
                                    Random_Number_Generate();
                                    game_state.hit_group_cnt++;
                                    game_state.successed_time++;
                                    game_state.reflash_cnt = 0;
                                }
                            }
                        }
                    }
                }

                if (game_state.hit_group_cnt <= 5)
                {
                    for (int i = 0; i <= 4; i++)
                    {
                        Board_Order_info[i].Big_group_number = game_state.hit_group_cnt + 1;
                    }
                    //如果0号装甲第一次激活,立刻变成不可激活状态,计时刷新，并且不再进入该函数
                    if (Big_Fu_info[numbers[0]].Hit_LED_state &&
                        !Big_Fu_info[numbers[1]].Hit_LED_state && !game_state.one_group_finished)
                    {
                        if (game_state.number0_time_reset == 0)
                        {
                            cnt_ms = 0;
                            Board_Order_info[numbers[0]].Board_Work = OFF;
                            game_state.number0_time_reset = 1;
                        }
                    }
                    //如果1号装甲第一次激活，立刻变成不可激活状态,计时刷新，并且不再进入该函数
                    else if (!Big_Fu_info[numbers[0]].Hit_LED_state &&
                             Big_Fu_info[numbers[1]].Hit_LED_state &&
                             !game_state.one_group_finished)
                    {
                        if (game_state.number1_time_reset == 0)
                        {
                            cnt_ms = 0;
                            Board_Order_info[numbers[1]].Board_Work = OFF;
                            game_state.number1_time_reset = 1;
                        }
                    }

                    //如果0号装甲第一次激活之后，1号装甲也被激活，击打组计数+1，计时刷新,重新随机分配0，1号装甲
                    if (Big_Fu_info[numbers[1]].Hit_LED_state &&
                        !Board_Order_info[numbers[0]].Board_Work)
                    {
                        if (game_state.number1_time_reset_ == 0)
                        {
                            cnt_ms = 0;
                            game_state.reflash_cnt = 0;
                            Board_Order_info[numbers[1]].Board_Work = OFF;
                            game_state.one_group_finished = 1;
                            game_state.number1_time_reset_ = 1;
                        }
                    }
                    //如果1号装甲第一次激活之后，0号装甲也被激活，击打组计数+1，计时刷新,重新随机分配0，1号装甲
                    else if (Big_Fu_info[numbers[0]].Hit_LED_state &&
                             !Board_Order_info[numbers[1]].Board_Work)
                    {
                        if (game_state.number0_time_reset_ == 0)
                        {
                            cnt_ms = 0;
                            game_state.reflash_cnt = 0;
                            Board_Order_info[numbers[0]].Board_Work = OFF;
                            game_state.one_group_finished = 1;
                            game_state.number0_time_reset_ = 1;
                        }
                    }

                    if (game_state.number0_time_reset && game_state.number1_time_reset_)
                    {
                        game_state.number1_time_reset = 0;
                        game_state.reflash_cnt++;
                        game_state.one_group_finished = 0;
                        if (game_state.reflash_cnt >= 60 &&
                            !Board_Order_info[numbers[0]].Board_Work &&
                            !Board_Order_info[numbers[1]].Board_Work)
                        {
                            game_state.First_Ring_number = Big_Fu_info[numbers[0]].Ring_number;
                            game_state.Second_Ring_number = Big_Fu_info[numbers[1]].Ring_number;
                            Random_Number_Generate();
                            game_state.number0_time_reset = 0;
                            game_state.number1_time_reset_ = 0;
                            game_state.hit_group_cnt++;
                            game_state.reflash_cnt = 0;
                            game_state.successed_time += 2;
                        }
                    }
                    else if (game_state.number1_time_reset && game_state.number0_time_reset_)
                    {
                        game_state.number0_time_reset = 0;
                        game_state.one_group_finished = 0;
                        game_state.reflash_cnt++;
                        if (game_state.reflash_cnt >= 60 &&
                            !Board_Order_info[numbers[0]].Board_Work &&
                            !Board_Order_info[numbers[1]].Board_Work)
                        {
                            game_state.First_Ring_number = Big_Fu_info[numbers[0]].Ring_number;
                            game_state.Second_Ring_number = Big_Fu_info[numbers[1]].Ring_number;
                            Random_Number_Generate();
                            game_state.number1_time_reset = 0;
                            game_state.number0_time_reset_ = 0;
                            game_state.hit_group_cnt++;
                            game_state.reflash_cnt = 0;
                            game_state.successed_time += 2;
                        }
                    }
                    if (game_state.hit_group_cnt != game_state.last_hit_group_cnt)
                    {
                        game_state.Total_ring_number +=
                            (game_state.First_Ring_number + game_state.Second_Ring_number);
                        game_state.First_Ring_number = 0;
                        game_state.Second_Ring_number = 0;
                    }
                    game_state.last_hit_group_cnt = game_state.hit_group_cnt;
                }
                if (game_state.hit_group_cnt == 5)
                {
                    for (int i = 0; i <= 4; i++)
                    {
                        Board_Order_info[i].Total_ring_number =
                            game_state.Total_ring_number * 10 / game_state.successed_time;
                    }
                }
            }

            //========================小符模式===============================
            else if (game_state.small_speed && !game_state.big_speed)
            {
                if (Board_Order_info[1].mode == MODE_SINGLE_SCORE) //如果指令数组中的模式为4
                {
                    for (int i = 0; i <= 4; i++)
                        Board_Order_info[i].Board_Work = OFF;
                }
                Board_Order_info[numbers[0]].Board_Work = ON;

                if (!game_state.fix_flag)
                {
                    if (game_state.test_yes_1 == 1 && game_state.test_yes_2 == 1)
                    {
                        //如果0号装甲在2.5s内没有被激活，并且0号装甲的状态为ON，则重置计时，重新计时
                        if (cnt_ms >= 2400 && Big_Fu_info[numbers[0]].Hit_LED_state == OFF &&
                            Board_Order_info[numbers[0]].Board_Work == ON)
                        {
                            game_state.Reset = 1;
                            cnt_ms = 0;
                        }
                        else if (cnt_ms >= 2400 && Big_Fu_info[numbers[1]].Hit_LED_state == OFF &&
                                 Board_Order_info[numbers[1]].Board_Work == ON)
                        {
                            game_state.Reset = 1;
                            cnt_ms = 0;
                        }
                        else if (cnt_ms >= 2400 && Big_Fu_info[numbers[2]].Hit_LED_state == OFF &&
                                 Board_Order_info[numbers[2]].Board_Work == ON)
                        {
                            game_state.Reset = 1;
                            cnt_ms = 0;
                        }
                        else if (cnt_ms >= 2400 && Big_Fu_info[numbers[3]].Hit_LED_state == OFF &&
                                 Board_Order_info[numbers[3]].Board_Work == ON)
                        {
                            game_state.Reset = 1;
                            cnt_ms = 0;
                        }
                        else if (cnt_ms >= 2400 && Big_Fu_info[numbers[4]].Hit_LED_state == OFF &&
                                 Board_Order_info[numbers[4]].Board_Work == ON)
                        {
                            game_state.Reset = 1;
                            cnt_ms = 0;
                        }
                    }
                }

                //如果0号装甲在2.5s内被激活，并且0号装甲的状态为ON，则重置计时，0号装甲的状态变为OFF，计时重置为0，击打组计数+1
                //如果1号装甲在2.5s内被激活，并且1号装甲的状态为ON，则重置计时，1号装甲的状态变为OFF，计时重置为0，击打组计数+1
                //如果2号装甲在2.5s内被激活，并且2号装甲的状态为ON，则重置计时，2号装甲的状态变为OFF，计时重置为0，击打组计数+1
                //如果3号装甲在2.5s内被激活，并且3号装甲的状态为ON，则重置计时，3号装甲的状态变为OFF，计时重置为0，击打组计数+1
                //如果4号装甲在2.5s内被激活，并且4号装甲的状态为ON，则重置计时，4号装甲的状态变为OFF，计时重置为0，击打组计数+1
                if (game_state.test_yes_2 == 1 && Big_Fu_info[numbers[0]].Hit_LED_state == ON &&
                    game_state.number0_time_reset == 0)
                {
                    game_state.hit_cnt++;
                    Board_Order_info[numbers[1]].Board_Work = ON;
                    cnt_ms = 0;
                    game_state.number0_time_reset = 1;
                }
                if (game_state.test_yes_2 == 1 && Big_Fu_info[numbers[1]].Hit_LED_state == ON &&
                    game_state.number1_time_reset == 0)
                {
                    game_state.hit_cnt++;
                    Board_Order_info[numbers[2]].Board_Work = ON;
                    cnt_ms = 0;
                    game_state.number1_time_reset = 1;
                }
                if (game_state.test_yes_2 == 1 && Big_Fu_info[numbers[2]].Hit_LED_state == ON &&
                    game_state.number2_time_reset == 0)
                {
                    game_state.hit_cnt++;
                    Board_Order_info[numbers[3]].Board_Work = ON;
                    cnt_ms = 0;
                    game_state.number2_time_reset = 1;
                }
                if (game_state.test_yes_2 == 1 && Big_Fu_info[numbers[3]].Hit_LED_state == ON &&
                    game_state.number3_time_reset == 0)
                {
                    game_state.hit_cnt++;
                    Board_Order_info[numbers[4]].Board_Work = ON;
                    cnt_ms = 0;
                    game_state.number3_time_reset = 1;
                }
                if (game_state.test_yes_2 == 1 && Big_Fu_info[numbers[4]].Hit_LED_state == ON &&
                    game_state.number4_time_reset == 0)
                {
                    game_state.hit_cnt++;
                    Board_Order_info[0].Total_ring_number =
                        Big_Fu_info[0].Ring_number + Big_Fu_info[1].Ring_number +
                        Big_Fu_info[2].Ring_number + Big_Fu_info[3].Ring_number +
                        Big_Fu_info[4].Ring_number;
                    Board_Order_info[1].Total_ring_number = Board_Order_info[0].Total_ring_number;
                    Board_Order_info[2].Total_ring_number = Board_Order_info[0].Total_ring_number;
                    Board_Order_info[3].Total_ring_number = Board_Order_info[0].Total_ring_number;
                    Board_Order_info[4].Total_ring_number = Board_Order_info[0].Total_ring_number;
                    game_state.number4_time_reset = 1;
                }
            }

            //误击处理
            if (Big_Fu_info[numbers[0]].hit_wrong)
            {
                if (!game_state.Reset)
                    game_state.Reset = 1;
            }
            else if (Big_Fu_info[numbers[1]].hit_wrong)
            {
                if (!game_state.Reset)
                    game_state.Reset = 1;
            }
            else if (Big_Fu_info[numbers[2]].hit_wrong)
            {
                if (!game_state.Reset)
                    game_state.Reset = 1;
            }
            else if (Big_Fu_info[numbers[3]].hit_wrong)
            {
                if (!game_state.Reset)
                    game_state.Reset = 1;
            }
            else if (Big_Fu_info[numbers[4]].hit_wrong)
            {
                game_state.Reset = 1;
            }

            //组数和击打数达到5时，且Reset标志为1，执行复位操作
            if ((game_state.hit_group_cnt >= 5 || game_state.hit_cnt >= 5) && game_state.Reset == 1)
            {
                reset_mode_time_state();
            }

            if (game_state.Reset) //重置
            {
                for (int i = 0; i <= 4; i++)
                {
                    Board_Order_info[i].Board_Work = OFF;
                    Board_Order_info[i].Total_ring_number = 0;
                    Board_Order_info[numbers[i]].enable_ready = ON;
                }

                cnt_ms = 0;
                game_state.Total_ring_number = 0;
                game_state.number0_time_reset = 0;
                game_state.number1_time_reset = 0;
                game_state.number2_time_reset = 0;
                game_state.number3_time_reset = 0;
                game_state.number4_time_reset = 0;
                game_state.number0_time_reset_ = 0;
                game_state.number1_time_reset_ = 0;
                game_state.hit_group_cnt = 0;
                game_state.hit_cnt = 0;
                game_state.last_hit_group_cnt = 0;
                game_state.successed_time = 0;
                display_state.last_ring = 0;
                display_state.display_mode = 0;
                game_state.reflash_cntt++; //here 自增计数

                //WS_ShowNum_TimeRing(0,0,NUM_RED,NUM_GREEN,NUM_BLUE);
                for (int i = 0; i <= 4; i++)
                {
                    Board_Order_info[i].Big_group_number = 0;
                }
                if (game_state.reflash_cntt >= 50)
                {
                    game_state.Reset = 0;
                    if (!game_state.fix_flag)
                    {
                        Random_Number_Generate();
                        game_state.reflash_cntt = 0;
                    }
                }
            }

            //=======================遥控器控制启停和大小符切换=========================
            motor_state.s2_down_now = rc.info->s2;
            if (motor_state.s2_down_last != motor_state.s2_down_now &&
                rc.info->s2 == 2) //只有状态发生变化且进入下位
            {
                motor_state.motor_control = !motor_state.motor_control; //运行／停止翻转

                if (motor_state.motor_control)
                    motor_state.change_direction =
                        !motor_state.change_direction;     //每次切到运行时 翻转一次方向标志
                motor_state.a_x_1000 = rand() % 265 + 780; //用rand重新生成
                motor_state.a_x_1 = motor_state.a_x_1000 / 1000.0f; //振幅取0.780～1.044

                motor_state.w_x_1000 = rand() % 116 + 1884;
                motor_state.w_x_1 = motor_state.w_x_1000 / 1000.0f; //角频率取1.884～1.999

                motor_state.b = 2.09f - motor_state.a_x_1;
            }
            motor_state.s2_down_last = motor_state.s2_down_now;

            if (motor_state.motor_control == 0) //不允许运行时发零电流
            {
                pid_spd[0].pos_out = 0;
                CAN_cmd_motor(0, 0, 0, 0);
            }

            if (CH0_VALUE <= -600 && CH1_VALUE >= 600) //摇杆组合切小符
            {
                reset_mode_time_state();
                game_state.small_speed = 1;
                game_state.big_speed = 0;
                if (!game_state.Reset)
                    game_state.Reset = 1;
            }
            if (CH2_VALUE >= 600 && CH3_VALUE >= 600) //摇杆组合切大符
            {
                reset_mode_time_state();
                game_state.small_speed = 0;
                game_state.big_speed = 1;
                if (!game_state.Reset)
                    game_state.Reset = 1;
            }
            if (game_state.big_speed == 1 && SW1_UP) //选择大符单／双目标分支
            {
                game_state.test_yes_3 = 0;
            }
            else
            {
                game_state.test_yes_3 = 1;
            }

            if (!game_state.small_speed && game_state.big_speed)
            {
                /* 首次进入大符模式时计算相位偏移，使正弦不从0开始  
                首次切入大符时，从当前实际转速反解出正弦相位，让曲线“无缝衔接”当前速度，
                而不是从 sin(0)=0 开始突跳。 */
                if (!motor_state.prev_big_speed)
                {
                    if (fabsf(motor_state.a_x_1) < 1e-6f)
                    {
                        motor_state.sin_phase = 0.0f; //初始幅度接近0，相位偏移直接为0
                    }
                    else
                    {
                        float tmp =
                            (motor_state.motor_speed / 907.0f - motor_state.b) / motor_state.a_x_1;
                        if (tmp > 1.0f)
                            tmp = 1.0f;
                        else if (tmp < -1.0f)
                            tmp = -1.0f;

                        motor_state.sin_phase =
                            asinf(tmp) - motor_state.w_x_1 * usTms / 1000.0f; //反解相位
                    }
                    motor_state.prev_big_speed = 1; //避免每轮重复计算相位
                }

                motor_state.sin_value =
                    sin(motor_state.w_x_1 * usTms / 1000.0f + motor_state.sin_phase);
                motor_state.motor_speed =
                    (motor_state.a_x_1 * motor_state.sin_value + motor_state.b) *
                    907; //目标速度rpm，因为pid反馈就是rpm

                for (int i = 0; i <= 4; i++)
                {
                    Board_Order_info[i].Small_or_Big = BIG;
                }
            }

            else if (game_state.small_speed && !game_state.big_speed)
            {
                /* 离开大符模式，允许下一次进入时重新计算相位 */
                motor_state.prev_big_speed = 0;
                motor_state.motor_speed = 950; //目标速度rpm
                for (int i = 0; i <= 4; i++)
                {
                    Board_Order_info[i].Small_or_Big = SMALL;
                }
            }

            if (motor_state.motor_control == 1)
            {
                if (motor_state.change_direction)
                    motor_state.motor_speed = -motor_state.motor_speed; //翻转方向
                pid_calc(&pid_spd[0], motor_measure[0].speed_rpm,
                         motor_state.motor_speed); //pid计算
                pid_spd[0].pout = 0;
                pid_spd[0].iout = 0; //积分每轮都被请？？？？？？？？
                CAN_cmd_motor(0, 0, pid_spd[0].pos_out, 0);
            }
            if (!motor_state.motor_control)
            {
                pid_spd[0].pout = 0;
                pid_spd[0].iout = 0;
            }

            static uint8_t last_sw2 = 0xFF;
            uint8_t now_sw2 = rc.info->s2;
            //======================拨杆2变化时切颜色============================
            if (now_sw2 != last_sw2)
            {
                if (SW2_MID)
                {
                    game_state.color = BLUE;
                    WS_Write_R(0, 0, 60); // R标蓝
                }
                else if (SW2_UP)
                {
                    WS_Write_R(60, 0, 0); // R标红
                    game_state.color = RED;
                }
                last_sw2 = now_sw2;
            }

            if (SW1_DOWN) //一直亮某一个，打中了还是亮那一个
            {
                for (int i = 0; i <= 4; i++)
                {
                    // Board_Order_info[i].mode = 2;
                    Board_Order_info[i].mode = MODE_SINGLE_SCORE;
                }
                game_state.test_yes_2 = 0;
                game_state.test_yes_1 = 1;
            }

            if (SW1_MID) //正常模式
            {
                for (int i = 0; i <= 4; i++)
                {
                    Board_Order_info[i].mode = 3;
                }
                game_state.test_yes_1 = 1;
                game_state.test_yes_2 = 1;
            }

            if (CH3_VALUE <= -600 && CH2_VALUE == 0 &&
                ring_mode == 0) //左摇杆往下，RGB测试 或者不切换扇叶
            {
                for (int i = 0; i <= 4; i++)
                {
                    Board_Order_info[i].mode = 1;
                }
                game_state.fix_flag = 1;
            }
            else
            {
                game_state.fix_flag = 0;
            }

            if (!game_state.small_speed && game_state.big_speed)
            {
                if (CH3_VALUE <= -600 && CH2_VALUE <= -600)
                {
                    ring_mode = most_ring;
                }
                else if (CH3_VALUE >= 600 && CH2_VALUE <= -600)
                {
                    ring_mode = all_ring;
                }
                else if (CH3_VALUE <= -600 && CH2_VALUE >= 600)
                {
                    ring_mode = few_ring;
                }
            }
            else
            {
                ring_mode = all_ring;
            }

            if (SW1_UP && !game_state.small_speed && game_state.big_speed) //正常模式
            {
                for (int i = 0; i <= 4; i++)
                {
                    Board_Order_info[i].mode = 3;
                }
                game_state.test_yes_1 = 1;
                game_state.test_yes_2 = 1;
            }
            else
            {
                game_state.test_yes_3 = 1;
            }
            if (SW1_UP && game_state.small_speed && !game_state.big_speed) //无限制一直亮直到你打中
            {
                for (int i = 0; i <= 4; i++)
                {
                    Board_Order_info[i].mode = 3;
                }
                game_state.test_yes_1 = 0;
                game_state.test_yes_2 = 1;
            }
            /*	以下是有关数码管灯亮逻辑*/
            /*################light_begin####################*/
            uint8_t has_hit_now = 0;
            for (int i = 0; i <= 4; i++)
            {
                uint8_t ring_now = u8_limit_0_99((uint16_t)(Big_Fu_info[i].Ring_number));
                if (Big_Fu_info[i].Hit_LED_state == ON ||
                    (SW1_DOWN && ring_now > 0 && ring_now != display_state.last_hit_ring))
                {
                    has_hit_now = 1;
                    //击打完成前储存击打环数
                    display_state.last_hit_ring = ring_now;
                }
            }
            /* 计时逻辑：开始->运行->完成停止；超时/重置后重新开始 */
            if (!game_state.small_speed && game_state.big_speed)
            {
                // 大符：首次击打后才开始计时
                if (!display_state.big_time_running && !display_state.big_time_done &&
                    (game_state.hit_group_cnt > 0 || game_state.number0_time_reset ||
                     game_state.number1_time_reset || game_state.number0_time_reset_ ||
                     game_state.number1_time_reset_))
                {
                    display_state.Time_big = 0.0f;
                    display_state.big_time_running = 1;
                }
                // 大符计时累加
                if (display_state.big_time_running && !display_state.big_time_done)
                {
                    display_state.Time_big += dt_s;
                }
                // 大符完成后停止计时
                if (game_state.hit_group_cnt >= 5)
                {
                    display_state.big_time_done = 1;
                    display_state.big_time_running = 0;
                }
                display_state.Time = time_to_u8_0_99(display_state.Time_big);
            }
            else if (game_state.small_speed && !game_state.big_speed)
            {
                // 小符：首次击打后才开始计时
                if (!display_state.small_time_running && !display_state.small_time_done &&
                    (game_state.hit_cnt > 0))
                {
                    display_state.Time_small = 0.0f;
                    display_state.small_time_running = 1;
                }
                // 小符计时累加
                if (display_state.small_time_running && !display_state.small_time_done)
                {
                    display_state.Time_small += dt_s;
                }
                // 小符完成后停止计时（按有效击打次数判定，避免旧命中电平残留）
                if (game_state.hit_cnt >= 5)
                {
                    display_state.small_time_done = 1;
                    display_state.small_time_running = 0;
                }
                display_state.Time = time_to_u8_0_99(display_state.Time_small);
            }
            else
            {
                display_state.Time = 0;
            }
            // has_hit_now 扫描已在本段开头完成，这里不重复扫描

            uint8_t time_running_now =
                ((display_state.big_time_running && !display_state.big_time_done) ||
                 (display_state.small_time_running && !display_state.small_time_done));
            uint8_t hit_done_now = (display_state.big_time_done || display_state.small_time_done);
            uint8_t ring_to_show = u8_limit_0_99(Board_Order_info[0].Total_ring_number);

            // 合并显示逻辑：统一计算要显示的 display_state.Time/Ring，任一变化才刷新
            uint8_t show_time = display_state.last_time;
            uint8_t show_ring = display_state.last_ring;

            if (time_running_now)
            {
                show_time = display_state.Time;
                show_ring = display_state.last_hit_ring;
                display_state.display_mode = 1;
            }
            else if (SW1_DOWN && has_hit_now) // 单发模式：受击时显示当前环数
            {
                show_time = 0;
                show_ring = display_state.last_hit_ring;
                display_state.display_mode = 2;
            }
            else if (hit_done_now) // 击打完成后：显示环数
            {
                show_ring = ring_to_show;
                display_state.display_mode = 2;
            }

            if (show_time != display_state.last_time || show_ring != display_state.last_ring)
            {
                WS_ShowNum_TimeRing(show_ring, show_time, NUM_RED, NUM_GREEN, NUM_BLUE);
                display_state.last_time = show_time;
                display_state.last_ring = show_ring;
            }
            /*####################light_end################*/
        }
        osDelay(5);
    }
    /* USER CODE END Device_control */
}
