/**
 * @file rgb_modes.c
 * @brief 灯光测试、传感器测试与单点训练灯效。
 */
#include "rgb_state.h"
/* 单点训练灯效私有缓存；各成员复位条件不同，不能简单合并清零。 */
typedef struct
{
    uint8_t last_score; // 单点训练最近有效环数；误击或停止工作时清零，采到 1～10 环时更新
    int8_t first; // 0 尚未首次绘制、1 已绘制；首次进入单点训练置 1，保留原逻辑不在模式切换时复位
    int8_t llast_score; // 上次处理的训练成绩；成绩变化时更新，不随 last_score 的清零自动清零
} SingleScoreState;
static SingleScoreState single_score;
/* 依次写入灯区并延时；实际装载仍在 Total_Control 末尾，逐区效果取决于刷新方式。 */
void RGB_Test_Control(void)
{
    /*模式*/
    if (Big_Fu_info[BOARD_NUMBER].Color == BLUE)
    {
        //设置两套RGB亮度。
        Dafu_color_set.red = 0;
        Dafu_color_set.green = BLUE_GREEN;
        Dafu_color_set.blue = BLUE_NUM; //前三个用于普通灯区

        Dafu_color_set.circle_red = 0;
        Dafu_color_set.circle_green = CIRCLE_BLUE_GREEN;
        Dafu_color_set.circle_blue = CIRCLE_BLUE_NUM;
    }

    if (Big_Fu_info[BOARD_NUMBER].Color == RED)
    {
        Dafu_color_set.red = RED_NUM;
        Dafu_color_set.green = 0;
        Dafu_color_set.blue = 0;
        Dafu_color_set.circle_red = CIRCLE_RED_NUM;
        Dafu_color_set.circle_green = 0;
        Dafu_color_set.circle_blue = 0;
    }

    WS_CloseAll_FRAME_UP();
    WS_CloseAll_Circle();
    WS_CloseAll_RECTANGLE();
    WS_CloseAll_FRAME();

    HAL_Delay(SELF_TEST_DELAY); //写入上边框颜色
    WS_WriteAll_RGB_Frame_up(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                             Dafu_color_set.circle_blue);

    HAL_Delay(SELF_TEST_DELAY); //等待后清上边框
    WS_CloseAll_FRAME_UP();

    HAL_Delay(SELF_TEST_DELAY); //写矩形区域
    WS_WriteAll_RGB_Rect(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                         Dafu_color_set.circle_blue);

    HAL_Delay(SELF_TEST_DELAY); //等待后清矩形区域
    WS_CloseAll_RECTANGLE();

    HAL_Delay(SELF_TEST_DELAY);
    WS_WriteAll_RGB_Frame(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                          Dafu_color_set.circle_blue);

    HAL_Delay(SELF_TEST_DELAY);
    WS_CloseAll_FRAME();

    //===================依次写入十个环的颜色=========================
    HAL_Delay(SELF_TEST_DELAY);
    WS_Write_RGB_ONE_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                          Dafu_color_set.circle_blue);

    HAL_Delay(SELF_TEST_DELAY);
    WS_Write_RGB_TWO_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                          Dafu_color_set.circle_blue);

    HAL_Delay(SELF_TEST_DELAY);
    WS_Write_RGB_THREE_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                            Dafu_color_set.circle_blue);

    HAL_Delay(SELF_TEST_DELAY);
    WS_Write_RGB_FOUR_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                           Dafu_color_set.circle_blue);

    HAL_Delay(SELF_TEST_DELAY);
    WS_Write_RGB_FIVE_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                           Dafu_color_set.circle_blue);

    HAL_Delay(SELF_TEST_DELAY);
    WS_Write_RGB_SIX_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                          Dafu_color_set.circle_blue);

    HAL_Delay(SELF_TEST_DELAY);
    WS_Write_RGB_SEVEN_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                            Dafu_color_set.circle_blue);

    HAL_Delay(SELF_TEST_DELAY);
    WS_Write_RGB_EIGHT_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                            Dafu_color_set.circle_blue);

    HAL_Delay(SELF_TEST_DELAY); //这里 第9环最初使用普通green，现在改成circle_green
    WS_Write_RGB_NINE_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                           Dafu_color_set.circle_blue);

    HAL_Delay(SELF_TEST_DELAY);
    WS_Write_RGB_TEN_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                          Dafu_color_set.circle_blue);

    HAL_Delay(SELF_TEST_DELAY);
}

/* 传感器测试：未记录触发的环显示绿色，已触发的环熄灭。 */
void Target_Test_Control(void)
{

    Dafu_color_set.green = GREEN_NUM; //设置绿色亮度
    Big_Fu_info[BOARD_NUMBER].Single_Hit_State = 0;
    Big_Fu_info[BOARD_NUMBER].Hit_LED_state = 0;
    Big_Fu_info[BOARD_NUMBER].Ring_number = 0;
    Big_Fu_info[BOARD_NUMBER].hit_wrong = 0; //清普通反馈状态

    LED_rectangle_current(0, Dafu_color_set.green, 0); //生成绿色矩形动态效果

    //记录为0 → 亮绿色    记录为1 → 熄灭 也就是击打后从绿色变黑
    if (Rings_Key_record.one_ring_record == 0)
    {
        WS_Write_RGB_ONE_RING(0, Dafu_color_set.green, 0);
    }
    else
    {
        WS_Write_RGB_ONE_RING(0, 0, 0);
    }
    if (Rings_Key_record.two_ring_record == 0)
    {
        WS_Write_RGB_TWO_RING(0, Dafu_color_set.green, 0);
    }
    else
    {
        WS_Write_RGB_TWO_RING(0, 0, 0);
    }
    if (Rings_Key_record.three_ring_record == 0)
    {
        WS_Write_RGB_THREE_RING(0, Dafu_color_set.green, 0);
    }
    else
    {
        WS_Write_RGB_THREE_RING(0, 0, 0);
    }
    if (Rings_Key_record.four_ring_record == 0)
    {
        WS_Write_RGB_FOUR_RING(0, Dafu_color_set.green, 0);
    }
    else
    {
        WS_Write_RGB_FOUR_RING(0, 0, 0);
    }
    if (Rings_Key_record.five_ring_record == 0)
    {
        WS_Write_RGB_FIVE_RING(0, Dafu_color_set.green, 0);
    }
    else
    {
        WS_Write_RGB_FIVE_RING(0, 0, 0);
    }
    if (Rings_Key_record.six_ring_record == 0)
    {
        WS_Write_RGB_SIX_RING(0, Dafu_color_set.green, 0);
    }
    else
    {
        WS_Write_RGB_SIX_RING(0, 0, 0);
    }

    if (Rings_Key_record.seven_ring_record == 0)
    {
        WS_Write_RGB_SEVEN_RING(0, Dafu_color_set.green, 0);
    }
    else
    {
        WS_Write_RGB_SEVEN_RING(0, 0, 0);
    }

    if (Rings_Key_record.eight_ring_record == 0)
    {
        WS_Write_RGB_EIGHT_RING(0, Dafu_color_set.green, 0);
    }
    else
    {
        WS_Write_RGB_EIGHT_RING(0, 0, 0);
    }

    if (Rings_Key_record.nine_ring_record == 0)
    {
        WS_Write_RGB_NINE_RING(0, Dafu_color_set.green, 0);
    }
    else
    {
        WS_Write_RGB_NINE_RING(0, 0, 0);
    }

    if (Rings_Key_record.ten_ring_record == 0)
    {
        WS_Write_RGB_TEN_RING(0, Dafu_color_set.green, 0);
    }
    else
    {
        WS_Write_RGB_TEN_RING(0, 0, 0);
    }
}

/* 单点训练：维持待击打图案并记录最近环数；原版注释掉的数字绘制仍不启用。 */
void DAFU_SingleScore_Control(void)
{
    /* 颜色实时更新 */
    Big_Fu_info[BOARD_NUMBER].Color = Board_Order_info[BOARD_NUMBER].Set_Color;

    /* ===============hit_wrong 误击处理保持一致 =================*/
    //有误击，先清灯、清状态，再结束本轮
    if (Big_Fu_info[BOARD_NUMBER].hit_wrong)
    {
        WS_WriteAll_RGB_Frame(0, 0, 0);
        // WS_WriteAll_RGB_Rect(0,0,0);
        WS_WriteAll_RGB_REC(0, 0, 0);
        WS_WriteAll_RGB_Frame_up(0, 0, 0);
        WS_CloseAll_Circle();

        Big_Fu_info[BOARD_NUMBER].hit_wrong = 0; /// 消费掉本次误击标志
        Big_Fu_info[BOARD_NUMBER].Hit_LED_state = 0;
        Big_Fu_info[BOARD_NUMBER].Single_Hit_State = 0;
        Big_Fu_info[BOARD_NUMBER].Ring_number = 0;
        single_score.last_score = 0;
        return;
    }

    /* 颜色配置沿用你原来的 */
    if (Big_Fu_info[BOARD_NUMBER].Color == BLUE)
    {
        Dafu_color_set.red = 0;
        Dafu_color_set.green = BLUE_GREEN;
        Dafu_color_set.blue = BLUE_NUM;
        Dafu_color_set.circle_red = 0;
        Dafu_color_set.circle_green = CIRCLE_BLUE_GREEN;
        Dafu_color_set.circle_blue = CIRCLE_BLUE_NUM;
    }
    else if (Big_Fu_info[BOARD_NUMBER].Color == RED)
    {
        Dafu_color_set.red = RED_NUM;
        Dafu_color_set.green = 0;
        Dafu_color_set.blue = 0;
        Dafu_color_set.circle_red = CIRCLE_RED_NUM;
        Dafu_color_set.circle_blue = 0;
        Dafu_color_set.circle_green = 0;
    }
    if (single_score.first == 0)
    { //一次性的矩形填色
        WS_WriteAll_RGB_Rect(Dafu_color_set.red, Dafu_color_set.green, Dafu_color_set.blue);
        single_score.first = 1;
    }

    /* 不工作就全灭并清状态 */
    if (Board_Order_info[BOARD_NUMBER].Board_Work == 0)
    {
        WS_WriteAll_RGB_Frame(0, 0, 0);
        WS_WriteAll_RGB_Rect(0, 0, 0);
        WS_WriteAll_RGB_REC(0, 0, 0);
        WS_WriteAll_RGB_Frame_up(0, 0, 0);
        WS_CloseAll_Circle();

        Big_Fu_info[BOARD_NUMBER].Hit_LED_state = 0;
        Big_Fu_info[BOARD_NUMBER].Single_Hit_State = 0;
        Big_Fu_info[BOARD_NUMBER].Ring_number = 0;
        single_score.last_score = 0;
        return;
    }

    /* ===== 工作状态：圆环保持激活 （可击打的瞄准图案===== */
    WS_Write_Cross(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                   Dafu_color_set.circle_blue);
    WS_Write_RGB_TWO_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                          Dafu_color_set.circle_blue);
    WS_Write_RGB_SIX_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                          Dafu_color_set.circle_blue);
    WS_Write_RGB_NINE_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                           Dafu_color_set.circle_blue);
    LED_rectangle_current(Dafu_color_set.red, Dafu_color_set.green, Dafu_color_set.blue);
    WS_WriteAll_RGB_Frame(0, 0, 0);

    /* ===== 灯臂一直亮（不熄灭） ===== */
    //WS_WriteAll_RGB_REC(Dafu_color_set.red, Dafu_color_set.green, Dafu_color_set.blue);
    //WS_WriteAll_RGB_Frame(Dafu_color_set.red, Dafu_color_set.green, Dafu_color_set.blue);

    /* ===== 显示单个得分：直接显示 Ring_number    当前不会因此显示成绩数字===== */
    if (Big_Fu_info[BOARD_NUMBER].Ring_number >= 1 && Big_Fu_info[BOARD_NUMBER].Ring_number <= 10)
    {
        single_score.last_score = Big_Fu_info[BOARD_NUMBER].Ring_number; //保存最近一次有效得分
    }

    if (DATA_DISPLAY == 1 && single_score.last_score != 0 &&
        single_score.last_score != single_score.llast_score)
    {

        // 你原来显示数字用的是 Frame_up + WS_Write_RGB_Figure，这里沿用
        //WS_WriteAll_RGB_Frame_up(Dafu_color_set.circle_red, Dafu_color_set.green, Dafu_color_set.circle_blue);
        //WS_Write_RGB_Figure(Dafu_color_set.red, Dafu_color_set.green, Dafu_color_set.blue, single_score.last_score);
        single_score.llast_score = single_score.last_score;

        //判断是否出现不同的得分，但目前没有画数字
    }
    else
    {
        WS_WriteAll_RGB_Frame_up(0, 0, 0);
    }
}
