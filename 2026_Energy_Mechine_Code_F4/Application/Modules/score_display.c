/**
 * @file score_display.c
 * @brief 比赛计时、成绩显示与重复刷新抑制。
 */
#include "score_display.h"
#include "../../../Common/energy_protocol.h"
#include "CAN_receive.h"
#include "WS2812.h"
#include "control_state.h"
#include "rp_config.h"

DisplayState display_state = {0};
/* 秒数四舍五入并限制到两位十进制显示范围。 */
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
/* 环数限制到 0～99，避免超出显示范围。 */
static uint8_t u8_limit_0_99(uint16_t v)
{
    if (v > 99)
        v = 99;
    return (uint8_t)v;
}

static void ScoreDisplay_ClearRoundState(void)
{
    display_state.Time = 0;
    display_state.last_time = 0;
    display_state.Time_big = 0.0f;
    display_state.Time_small = 0.0f;
    display_state.big_time_running = 0;
    display_state.big_time_done = 0;
    display_state.small_time_running = 0;
    display_state.small_time_done = 0;
    display_state.last_hit_ring = 0;
}

void ScoreDisplay_RemoteOffline(void)
{
    ScoreDisplay_ClearRoundState();
    display_state.last_ring = 0;
}

//清理大小符计时和部分显示状态，并显示“0000”。
/* 清计时和显示缓存，并立即显示零；不同于离线分支只清状态。 */
void ScoreDisplay_Reset(void)
{
    ScoreDisplay_ClearRoundState();
    WS_ShowNum_TimeRing(0, 0, NUM_RED, NUM_GREEN, NUM_BLUE);
}

// 仅处理成绩与时间显示，目标推进和电机控制由其他模块负责。
/* dt_s 为任务实际间隔秒数；首次有效击打后计时，整轮结束后停止并显示成绩。 */
void ScoreDisplay_Step(float dt_s)
{
    const uint8_t is_small = game_state.small_speed && !game_state.big_speed;
    const uint8_t is_big = !game_state.small_speed && game_state.big_speed;
    const uint8_t single_score_mode = is_small && Board_Order_info[0].mode == ENERGY_MODE_SINGLE_SCORE;
    uint8_t has_hit_now = 0;
    for (int i = 0; i <= 4; i++)
    {
        uint8_t ring_now = u8_limit_0_99((uint16_t)(Big_Fu_info[i].Ring_number));
        // 小符单点训练用环数变化识别未置命中标志的击打。
        if (Big_Fu_info[i].Hit_LED_state == ON ||
            (single_score_mode && ring_now > 0 && ring_now != display_state.last_hit_ring))
        {
            has_hit_now = 1;
            //击打完成前储存击打环数
            display_state.last_hit_ring = ring_now;
        }
    }
    /* 计时逻辑：开始->运行->完成停止；超时/重置后重新开始 */
    if (is_big)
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
    else if (is_small)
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
    }
    else if (single_score_mode && has_hit_now) // 单发模式：受击时显示当前环数
    {
        show_time = 0;
        show_ring = display_state.last_hit_ring;
    }
    else if (hit_done_now) // 击打完成后：显示环数
    {
        show_ring = ring_to_show;
    }

    if (show_time != display_state.last_time || show_ring != display_state.last_ring)
    {
        WS_ShowNum_TimeRing(show_ring, show_time, NUM_RED, NUM_GREEN, NUM_BLUE);
        display_state.last_time = show_time;
        display_state.last_ring = show_ring;
    }
}
