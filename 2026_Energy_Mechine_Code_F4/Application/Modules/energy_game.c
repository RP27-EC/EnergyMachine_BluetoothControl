/**
 * @file energy_game.c
 * @brief 大小符流程、目标切换、成绩累计与复位。
 * @details 按随机顺序选靶，处理命中换靶、超时和误击复位，整轮结束后汇总成绩。
 */
#include "energy_game.h"
#include "../../../Common/energy_protocol.h"
#include "CAN_receive.h"
#include "Device_control.h"
#include "control_state.h"
#include "rp_config.h"
#include "rp_math.h"
#include "score_display.h"

GameState game_state = {
    .small_speed = 1, .timeout_enabled = 1, .advance_on_hit = 1, .dual_target_enabled = 1};

void EnergyGame_RemoteOffline(void)
{
    game_state.small_speed = 1; //初始选择小符
    game_state.big_speed = 0;

    for (unsigned i = 0; i < ENERGY_BOARD_COUNT; ++i)
    {
        Board_Order_info[i].Board_Work = OFF;
    }
    game_state.fix_flag = 0;
    game_state.hit_group_cnt = 0;
}

/* 同步颜色并清准备标志，再推进游戏和复位；保留独立 if 的执行顺序。 */
void EnergyGame_Step(void)
{
    const uint8_t is_small = game_state.small_speed && !game_state.big_speed;
    const uint8_t is_big = !game_state.small_speed && game_state.big_speed;

    for (int i = 0; i <= 4; i++)
    {
        Board_Order_info[i].Set_Color = game_state.color;
        Board_Order_info[numbers[i]].enable_ready = OFF;
    }

    //===================大符状态，且选择单目标处理=================
    if (is_big && game_state.dual_target_enabled == 0)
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
                if (game_state.reflash_cnt >= 60 && !Board_Order_info[numbers[0]].Board_Work)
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
    if (is_big && game_state.dual_target_enabled == 1)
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
                            game_state.First_Ring_number = Big_Fu_info[numbers[0]].Ring_number;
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
            if (Big_Fu_info[numbers[0]].Hit_LED_state && !Big_Fu_info[numbers[1]].Hit_LED_state &&
                !game_state.one_group_finished)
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
                     Big_Fu_info[numbers[1]].Hit_LED_state && !game_state.one_group_finished)
            {
                if (game_state.number1_time_reset == 0)
                {
                    cnt_ms = 0;
                    Board_Order_info[numbers[1]].Board_Work = OFF;
                    game_state.number1_time_reset = 1;
                }
            }

            //如果0号装甲第一次激活之后，1号装甲也被激活，击打组计数+1，计时刷新,重新随机分配0，1号装甲
            if (Big_Fu_info[numbers[1]].Hit_LED_state && !Board_Order_info[numbers[0]].Board_Work)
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
                if (game_state.reflash_cnt >= 60 && !Board_Order_info[numbers[0]].Board_Work &&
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
                if (game_state.reflash_cnt >= 60 && !Board_Order_info[numbers[0]].Board_Work &&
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
    else if (is_small)
    {
        if (Board_Order_info[1].mode == ENERGY_MODE_SINGLE_SCORE) //如果指令数组中的模式为4
        {
            for (int i = 0; i <= 4; i++)
                Board_Order_info[i].Board_Work = OFF;
        }
        Board_Order_info[numbers[0]].Board_Work = ON;

        if (!game_state.fix_flag)
        {
            if (game_state.timeout_enabled == 1 && game_state.advance_on_hit == 1)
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
        if (game_state.advance_on_hit == 1 && Big_Fu_info[numbers[0]].Hit_LED_state == ON &&
            game_state.number0_time_reset == 0)
        {
            game_state.hit_cnt++;
            Board_Order_info[numbers[1]].Board_Work = ON;
            cnt_ms = 0;
            game_state.number0_time_reset = 1;
        }
        if (game_state.advance_on_hit == 1 && Big_Fu_info[numbers[1]].Hit_LED_state == ON &&
            game_state.number1_time_reset == 0)
        {
            game_state.hit_cnt++;
            Board_Order_info[numbers[2]].Board_Work = ON;
            cnt_ms = 0;
            game_state.number1_time_reset = 1;
        }
        if (game_state.advance_on_hit == 1 && Big_Fu_info[numbers[2]].Hit_LED_state == ON &&
            game_state.number2_time_reset == 0)
        {
            game_state.hit_cnt++;
            Board_Order_info[numbers[3]].Board_Work = ON;
            cnt_ms = 0;
            game_state.number2_time_reset = 1;
        }
        if (game_state.advance_on_hit == 1 && Big_Fu_info[numbers[3]].Hit_LED_state == ON &&
            game_state.number3_time_reset == 0)
        {
            game_state.hit_cnt++;
            Board_Order_info[numbers[4]].Board_Work = ON;
            cnt_ms = 0;
            game_state.number3_time_reset = 1;
        }
        if (game_state.advance_on_hit == 1 && Big_Fu_info[numbers[4]].Hit_LED_state == ON &&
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

    // 任一叶片上报误击，就请求复位。
    for (unsigned i = 0; i < ENERGY_BOARD_COUNT; ++i)
    {
        if (Big_Fu_info[i].hit_wrong)
        {
            game_state.Reset = 1;
            break;
        }
    }

    //组数和击打数达到5时，且Reset标志为1，执行复位操作
    if ((game_state.hit_group_cnt >= 5 || game_state.hit_cnt >= 5) && game_state.Reset == 1)
    {
        ScoreDisplay_Reset();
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
}
