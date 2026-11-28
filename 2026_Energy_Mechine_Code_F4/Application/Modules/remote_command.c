/**
 * @file remote_command.c
 * @brief 遥控输入转换为速度模式、颜色、测试和塌陷设置。
 */
#include "remote_command.h"
#include "../../../Common/energy_protocol.h"
#include "CAN_receive.h"
#include "Device_control.h"
#include "WS2812.h"
#include "control_state.h"
#include "rc.h"
#include "rp_config.h"
#include "score_display.h"

/* 两个摇杆分支按原顺序选大小符并请求复位，随后按左拨杆选择单目或双目。 */
void RemoteCommand_SelectGameMode(void)
{
    if (CH0_VALUE <= -600 && CH1_VALUE >= 600) //摇杆组合切小符
    {
        ScoreDisplay_Reset();
        game_state.is_small = 1;
        game_state.is_big = 0;
        if (!game_state.Reset)
            game_state.Reset = 1;
    }
    if (CH2_VALUE >= 600 && CH3_VALUE >= 600) //摇杆组合切大符
    {
        ScoreDisplay_Reset();
        game_state.is_small = 0;
        game_state.is_big = 1;
        if (!game_state.Reset)
            game_state.Reset = 1;
    }

    // 大符上档走单目，中档和下档走双目。
    game_state.dual_target_enabled = !(game_state.is_big && SW1_UP);
}
/* 更新颜色、训练/测试与塌陷配置；在游戏推进后调用，部分设置下一轮生效。 */
void RemoteCommand_UpdateMode(void)
{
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

    if (SW1_DOWN && game_state.is_small)
    {
        // 小符下档固定同一片叶片，供反复击打。
        for (unsigned i = 0; i < ENERGY_BOARD_COUNT; ++i)
        {
            // Board_Order_info[i].mode = 2;
            Board_Order_info[i].mode = ENERGY_MODE_SINGLE_SCORE;
        }
        game_state.advance_on_hit = 0;
        game_state.timeout_enabled = 1;
    }
    else if (SW1_MID || (SW1_DOWN && game_state.is_big))
    {
        // 中档和大符下档都下发正常命中模式。
        for (unsigned i = 0; i < ENERGY_BOARD_COUNT; ++i)
        {
            Board_Order_info[i].mode = ENERGY_MODE_NORMAL;
        }
        game_state.advance_on_hit = 1;
        game_state.timeout_enabled = 1;
    }

    if (CH3_VALUE <= -600 && CH2_VALUE == 0 && ring_mode == all_ring) //左摇杆往下，RGB测试 或者不切换扇叶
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

    if (game_state.is_big)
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

    if (SW1_UP && game_state.is_big) //正常模式
    {
        for (int i = 0; i <= 4; i++)
        {
            Board_Order_info[i].mode = 3;
        }
        game_state.timeout_enabled = 1;
        game_state.advance_on_hit = 1;
    }
    else
    {
        // 按本轮稍后的拨杆读数复核，当前不满足大符上档时设为双目。
        game_state.dual_target_enabled = 1;
    }
    if (SW1_UP && game_state.is_small) //无限制一直亮直到你打中
    {
        for (int i = 0; i <= 4; i++)
        {
            Board_Order_info[i].mode = 3;
        }
        game_state.timeout_enabled = 0;
        game_state.advance_on_hit = 1;
    }
    /*	以下是有关数码管灯亮逻辑*/
}
