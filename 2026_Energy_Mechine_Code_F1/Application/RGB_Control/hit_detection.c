/**
 * @file hit_detection.c
 * @brief 击打与误击判定，维护释放后重新允许击打的私有状态。
 */
#include "hit_detection.h"
#include "RGB_Control.h"
#include "target_sensor.h"

static HitDetectionState hit_state;
Rings_Key_record_t Rings_Key_record;

/* 由通信任务调用：释放检查 → 更新采样 → 判定击打/误击，更新反馈和环记录。 */
void Target_Data_Handle(void)
{
    //===================释放检查确定是否允许击打armed=1==========================
    uint8_t now_work = Board_Order_info[BOARD_NUMBER].Board_Work;

    //检测的是 F4 刚把叶片从停用切到工作，即 Board_Work 从 0 变 1，设 armed = 0，暂时不接收新击打
    if (now_work && !hit_state.last_work)
    {
        hit_state.armed = 0;
        hit_state.release_cnt = 0;
    }

    //此处采样用于释放检查，后续还会重新采样用于击打判定
    uint8_t hit_level = (Rings_Key.one_ring >= pressure) || (Rings_Key.two_ring >= pressure) ||
                        (Rings_Key.three_ring >= pressure) || (Rings_Key.four_ring >= pressure) ||
                        (Rings_Key.five_ring >= pressure) || (Rings_Key.six_ring >= pressure) ||
                        (Rings_Key.seven_ring >= pressure) || (Rings_Key.eight_ring >= pressure) ||
                        (Rings_Key.nine_ring >= pressure) || (Rings_Key.ten_ring >= pressure);

    //有工作但不允许击打
    if (now_work && !hit_state.armed)
    {
        if (!hit_level) // =0 期间没有压力触发
        {
            if (++hit_state.release_cnt >= 40) //计数用处在这
            {                                  // 连续 40 次检查未触发压力后允许新击打
                hit_state.armed = 1;           //允许接受新击打
            }
        }
        else // 期间又出现压力触发
        {
            hit_state.release_cnt = 0; // 仍在震动/按压，继续等待释放，计数条件重新进入判断
        }
    }

    //===================读取每环数据==========================

    // 更新十环读数
    TargetSensor_Update();

    //采样，用于击打判定
    hit_level = (Rings_Key.one_ring >= pressure) || (Rings_Key.two_ring >= pressure) ||
                (Rings_Key.three_ring >= pressure) || (Rings_Key.four_ring >= pressure) ||
                (Rings_Key.five_ring >= pressure) || (Rings_Key.six_ring >= pressure) ||
                (Rings_Key.seven_ring >= pressure) || (Rings_Key.eight_ring >= pressure) ||
                (Rings_Key.nine_ring >= pressure) || (Rings_Key.ten_ring >= pressure);

    //=====================分支判定击打/误击===========================
    //=====================主支更新反馈和环记录

    //记录有效击打的环数，处理相邻环记录冲突，或者将本次触发标记为误击

    //前两者：BOARD_NUMBER对应叶片已启用now_work=1，且`armed = 1`
    if ((now_work && hit_state.armed && Big_Fu_info[BOARD_NUMBER].Hit_LED_state == NO) ||
        Device_mode == MODE_TARGET_TEST)
    { //允许正常记录击打，或者处于传感器测试模式
        //在工作 + armed + 还没命中过 + 有读数

        if (hit_level)
        {

            hit_state.Target_hit_cnt = 1;

            //=================当前为正常模式3==================
            if (Device_mode == MODE_NORMAL)
            {
                //标记本板已经命中，供灯效和F4反馈使用
                Big_Fu_info[BOARD_NUMBER].Hit_LED_state = YES;
                WS_CloseAll_Circle();
                hit_state.armed = 0;
                hit_state.release_cnt = 0;
            }
            else if (Device_mode == 4)
            {
                //=================单点训练模式4==================
                //「小符＋左拨杆下档」：固定同一块叶片反复打，F4 数码灯显示最近一次受击环数

                //单点训练打中后，叶片继续显示瞄准图案，只暂停接受下一次击打，等传感器松开后再继续
                hit_state.armed = 0;
                hit_state.release_cnt = 0;

                /*区别这个模式4这里没有：
                Hit_LED_state = YES;     //把叶片标记为已命中。后面的击打逻辑看到这个标志，就不会再走首次命中的分支
                WS_CloseAll_Circle();    //清空圆环的灯光缓冲，随后由灯效逻辑显示命中效果
                因此它不会在这里进入正常模式那种固定命中状态*/
            }
        }

        //=================记录击打环数==================
        //按环号顺序判断，先触发的环号小，优先记录。每轮只记录一次击打环数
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

        //==============正常模式下=============的相邻环记录冲突消除==================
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
    { //在工作 + armed + 已经命中过(YES) + 有读数
        //==========已经命中Hit_LED_state==YES，又再次击打hit_level==1 -----设置位hit_wrong-误击===============
        //BOARD_NUMBER就是配置那边你会修改的数组编号，对应哪一个符叶
        Big_Fu_info[BOARD_NUMBER].hit_wrong = 1;
        Big_Fu_info[BOARD_NUMBER].Hit_LED_state = 0;
        Big_Fu_info[BOARD_NUMBER].Single_Hit_State = 0;
        Big_Fu_info[BOARD_NUMBER].Ring_number = 0;
        hit_state.Target_hit_cnt = 0;
        hit_state.armed = 0;
        hit_state.release_cnt = 0;
    }
    else if (Big_Fu_info[BOARD_NUMBER].Hit_LED_state == NO)
    { //BOARD_NUMBER对应叶片叶片不在工作 / 未命中状态 + 有读数，    检查计数与压力 → 可能误击

        //对应实际情况：小符点亮 B，你打到了这一轮没被选中的 A

        //重复击打检测间隔，调用该函数Target_Data_Handle处约 400ms（200 轮 × 2ms/轮）
        if (hit_state.Target_hit_cnt >= 200)
        {
            if (Rings_Key.one_ring >= pressure || Rings_Key.two_ring >= pressure ||
                Rings_Key.three_ring >= pressure || Rings_Key.four_ring >= pressure ||
                Rings_Key.five_ring >= pressure || Rings_Key.six_ring >= pressure ||
                Rings_Key.seven_ring >= pressure || Rings_Key.eight_ring >= pressure ||
                Rings_Key.nine_ring >= pressure || Rings_Key.ten_ring >= pressure)
            {
                //F4 收到后重置这一轮小符流程，再打乱顺序重新选靶
                Big_Fu_info[BOARD_NUMBER].hit_wrong = 1;
                hit_state.Target_hit_cnt = 0;
            }
        }
    }
    hit_state.last_work = now_work;
    hit_state.Target_hit_cnt++; //保存本轮状态，计数加1
}
