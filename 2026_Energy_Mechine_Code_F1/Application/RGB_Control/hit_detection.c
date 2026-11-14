/**
 * @file hit_detection.c
 * @brief 击打与误击判定，维护释放后重新允许击打的私有状态。
 */
#include "rgb_state.h"
/* 击打判定私有状态，保存于通信任务两次调用之间，不发送给 F4。 */
typedef struct
{
    uint16_t
        Target_hit_cnt; // 处理轮数；命中进入判定时置 1，部分误击分支清零，每轮末尾加 1；阈值 200 不是毫秒
    uint8_t last_work; // 上一轮 Board_Work；当前从 0 变 1 时清 armed 和 release_cnt，每轮末尾更新
    uint8_t armed;     // 0 等待释放、1 允许新击打；连续无压力达 40 轮置 1，激活或有效击打后清零
    uint16_t release_cnt; // 连续无压力轮数；仍有压力、叶片激活或有效击打时清零，达到 40 后允许击打
} HitDetectionState;
static HitDetectionState hit_state;
Rings_Key_record_t Rings_Key_record;
/* 由通信任务调用：释放检查 → 更新采样 → 判定击打/误击，更新反馈和环记录。 */
void Target_Data_Handle(void)
{
    //===================弹丸先松开sensor一会，再算下一次击打==========================
    uint8_t now_work = Board_Order_info[BOARD_NUMBER].Board_Work;
    if (now_work && !hit_state.last_work)
    {
        hit_state.armed = 0;
        hit_state.release_cnt = 0;
    }
    uint8_t hit_level = (Rings_Key.one_ring >= pressure) || (Rings_Key.two_ring >= pressure) ||
                        (Rings_Key.three_ring >= pressure) || (Rings_Key.four_ring >= pressure) ||
                        (Rings_Key.five_ring >= pressure) || (Rings_Key.six_ring >= pressure) ||
                        (Rings_Key.seven_ring >= pressure) || (Rings_Key.eight_ring >= pressure) ||
                        (Rings_Key.nine_ring >= pressure) || (Rings_Key.ten_ring >= pressure);

    if (now_work && !hit_state.armed)
    {
        if (!hit_level)
        {
            if (++hit_state.release_cnt >= 40)
            { // 连续 40 次检查未触发压力后允许新击打；按处理轮数计，不等同固定时长
                hit_state.armed = 1; //允许接受新击打
            }
        }
        else
        {                              // 期间又出现压力触发
            hit_state.release_cnt = 0; // 仍在震动/按压，继续等待释放
        }
    }

    //===================读取每环数据==========================

    // 释放检查沿用上一轮采样；此处才读取本轮数据，保持原处理顺序。
    TargetSensor_Update();

    hit_level = (Rings_Key.one_ring >= pressure) || (Rings_Key.two_ring >= pressure) ||
                (Rings_Key.three_ring >= pressure) || (Rings_Key.four_ring >= pressure) ||
                (Rings_Key.five_ring >= pressure) || (Rings_Key.six_ring >= pressure) ||
                (Rings_Key.seven_ring >= pressure) || (Rings_Key.eight_ring >= pressure) ||
                (Rings_Key.nine_ring >= pressure) || (Rings_Key.ten_ring >= pressure);

    //=======================模式选择=========================

    //记录有效击打的环数，处理相邻环记录冲突，或者将本次触发标记为误击

    if ((now_work && hit_state.armed && Big_Fu_info[BOARD_NUMBER].Hit_LED_state == NO) ||
        Device_mode == MODE_TARGET_TEST)
    { //允许正常记录击打，或者处于传感器测试模式
        if (hit_level)
        {

            hit_state.Target_hit_cnt = 1;
            if (Device_mode == MODE_NORMAL) //当前为正常模式3
            {
                Big_Fu_info[BOARD_NUMBER].Hit_LED_state =
                    YES; //标记本板已经命中，供灯效和F4反馈使用
                WS_CloseAll_Circle();
                hit_state.armed = 0;
                hit_state.release_cnt = 0;
            }
            else if (Device_mode == 4)
            {
                // 单点训练：不锁死灯效（圆环由新函数控制），但要“重新上保险”
                // 这样必须松手/压力回落后才能再次触发下一次命中
                hit_state.armed = 0;
                hit_state.release_cnt = 0;

                /*但这里没有：
Hit_LED_state = YES;
WS_CloseAll_Circle();
因此它不会在这里进入正常模式那种固定命中状态。*/
            }
        }

        if (Rings_Key.one_ring >= pressure)
        {
            Rings_Key_record.one_ring_record = 1;
            Big_Fu_info[BOARD_NUMBER].Ring_number = 1;
        }
        else if (Rings_Key.two_ring >= pressure)
        {
            Rings_Key_record.two_ring_record = 1;
            Big_Fu_info[BOARD_NUMBER].Ring_number = 2;
        }
        else if (Rings_Key.three_ring >= pressure)
        {
            Rings_Key_record.three_ring_record = 1;
            Big_Fu_info[BOARD_NUMBER].Ring_number = 3;
        }
        else if (Rings_Key.four_ring >= pressure)
        {
            Rings_Key_record.four_ring_record = 1;
            Big_Fu_info[BOARD_NUMBER].Ring_number = 4;
        }
        else if (Rings_Key.five_ring >= pressure)
        {
            Rings_Key_record.five_ring_record = 1;
            Big_Fu_info[BOARD_NUMBER].Ring_number = 5;
        }
        else if (Rings_Key.six_ring >= pressure)
        {
            Rings_Key_record.six_ring_record = 1;
            Big_Fu_info[BOARD_NUMBER].Ring_number = 6;
        }
        else if (Rings_Key.seven_ring >= pressure)
        {
            Rings_Key_record.seven_ring_record = 1;
            Big_Fu_info[BOARD_NUMBER].Ring_number = 7;
        }
        else if (Rings_Key.eight_ring >= pressure)
        {
            Rings_Key_record.eight_ring_record = 1;
            Big_Fu_info[BOARD_NUMBER].Ring_number = 8;
        }
        else if (Rings_Key.nine_ring >= pressure)
        {
            Rings_Key_record.nine_ring_record = 1;
            Big_Fu_info[BOARD_NUMBER].Ring_number = 9;
        }
        else if (Rings_Key.ten_ring >= pressure)
        {
            Rings_Key_record.ten_ring_record = 1;
            Big_Fu_info[BOARD_NUMBER].Ring_number = 10;
        }

        if (Device_mode == MODE_NORMAL)
        { //仅正常模式执行 相邻环记录 （1和2  2和3.。。）消除

            if (Rings_Key_record.one_ring_record && Rings_Key_record.two_ring_record)
            { //第1环与第2环的记录是否同时为1

                if (Rings_Key.one_ring >= Rings_Key.two_ring)
                { //只看较小环
                    Rings_Key_record.two_ring_record = 0;
                }
                else
                {
                    Rings_Key_record.one_ring_record = 0;
                }
            }
            else if (Rings_Key_record.two_ring_record && Rings_Key_record.three_ring_record)
            {
                if (Rings_Key.two_ring >= Rings_Key.three_ring)
                {
                    Rings_Key_record.three_ring_record = 0;
                }
                else
                {
                    Rings_Key_record.two_ring_record = 0;
                }
            }
            else if (Rings_Key_record.three_ring_record && Rings_Key_record.four_ring_record)
            {
                if (Rings_Key.three_ring >= Rings_Key.four_ring)
                {
                    Rings_Key_record.four_ring_record = 0;
                }
                else
                {
                    Rings_Key_record.three_ring_record = 0;
                }
            }
            else if (Rings_Key_record.four_ring_record && Rings_Key_record.five_ring_record)
            {
                if (Rings_Key.four_ring >= Rings_Key.five_ring)
                {
                    Rings_Key_record.five_ring_record = 0;
                }
                else
                {
                    Rings_Key_record.four_ring_record = 0;
                }
            }
            else if (Rings_Key_record.five_ring_record && Rings_Key_record.six_ring_record)
            {
                if (Rings_Key.five_ring >= Rings_Key.six_ring)
                {
                    Rings_Key_record.six_ring_record = 0;
                }
                else
                {
                    Rings_Key_record.five_ring_record = 0;
                }
            }
            else if (Rings_Key_record.six_ring_record && Rings_Key_record.seven_ring_record)
            {
                if (Rings_Key.six_ring >= Rings_Key.seven_ring)
                {
                    Rings_Key_record.seven_ring_record = 0;
                }
                else
                {
                    Rings_Key_record.six_ring_record = 0;
                }
            }
            else if (Rings_Key_record.seven_ring_record && Rings_Key_record.eight_ring_record)
            {
                if (Rings_Key.seven_ring >= Rings_Key.eight_ring)
                {
                    Rings_Key_record.eight_ring_record = 0;
                }
                else
                {
                    Rings_Key_record.seven_ring_record = 0;
                }
            }
            else if (Rings_Key_record.eight_ring_record && Rings_Key_record.nine_ring_record)
            {
                if (Rings_Key.eight_ring >= Rings_Key.nine_ring)
                {
                    Rings_Key_record.nine_ring_record = 0;
                }
                else
                {
                    Rings_Key_record.eight_ring_record = 0;
                }
            }
            else if (Rings_Key_record.nine_ring_record && Rings_Key_record.ten_ring_record)
            {
                if (Rings_Key.nine_ring >= Rings_Key.ten_ring)
                {
                    Rings_Key_record.ten_ring_record = 0;
                }
                else
                {
                    Rings_Key_record.nine_ring_record = 0;
                }
            }
        }
    }
    else if (now_work && hit_state.armed && Big_Fu_info[BOARD_NUMBER].Hit_LED_state == YES &&
             hit_level)
    { //=============已经命中，又再次击打 误击===============
        Big_Fu_info[BOARD_NUMBER].hit_wrong = 1;
        Big_Fu_info[BOARD_NUMBER].Hit_LED_state = 0;
        Big_Fu_info[BOARD_NUMBER].Single_Hit_State = 0;
        Big_Fu_info[BOARD_NUMBER].Ring_number = 0;
        hit_state.Target_hit_cnt = 0;
        hit_state.armed = 0;
        hit_state.release_cnt = 0;
    }
    else if (Big_Fu_info[BOARD_NUMBER].Hit_LED_state == NO)
    { //未命中且没有进入前面分支，检查计数与压力 → 可能误击

        //重复击打检测间隔
        if (hit_state.Target_hit_cnt >= 200)
        {

            if (Rings_Key.one_ring >= pressure || Rings_Key.two_ring >= pressure ||
                Rings_Key.three_ring >= pressure || Rings_Key.four_ring >= pressure ||
                Rings_Key.five_ring >= pressure || Rings_Key.six_ring >= pressure ||
                Rings_Key.seven_ring >= pressure || Rings_Key.eight_ring >= pressure ||
                Rings_Key.nine_ring >= pressure || Rings_Key.ten_ring >= pressure)
            {
                Big_Fu_info[BOARD_NUMBER].hit_wrong = 1;
                hit_state.Target_hit_cnt = 0;
            }
        }
    }
    hit_state.last_work = now_work;
    hit_state.Target_hit_cnt++; //保存本轮状态，计数加1
}
