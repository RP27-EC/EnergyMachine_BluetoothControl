#include "rgb_state.h"
#include "Config.h"






//烧录版本
uint8_t board_number = BOARD_NUMBER;
uint8_t reflash_cnt;
Dafu_color_set_t Dafu_color_set;


uint8_t Device_mode;
uint8_t Finish_flag;
//传感器击打检测压力阈值


//==================关闭各灯区并清除命中记录、环数和误击等状态。================
void RGB_Disable(void)
{
    WS_CloseAll_FRAME_UP();
    WS_CloseAll_Circle();
    WS_CloseAll_RECTANGLE();
    WS_CloseAll_FRAME();

    Rings_Key_record.one_ring_record = 0;
    Rings_Key_record.two_ring_record = 0;
    Rings_Key_record.three_ring_record = 0;
    Rings_Key_record.four_ring_record = 0;
    Rings_Key_record.five_ring_record = 0;
    Rings_Key_record.six_ring_record = 0;
    Rings_Key_record.seven_ring_record = 0;
    Rings_Key_record.eight_ring_record = 0;
    Rings_Key_record.nine_ring_record = 0;
    Rings_Key_record.ten_ring_record = 0;
    Big_Fu_info[BOARD_NUMBER].Single_Hit_State = 0;
    Big_Fu_info[BOARD_NUMBER].Hit_LED_state = 0;
    Big_Fu_info[BOARD_NUMBER].Ring_number = 0;
    Big_Fu_info[BOARD_NUMBER].hit_wrong = 0;
    Finish_flag = 0;
}

//===================按顺序设置各灯区颜色进行灯光测试，但当前刷新方式可能使逐区亮灭效果无法完整呈现==========================




/*读取并处理每环数据*/

//检测击打计数器

//是否已经准备好接受下一次击打，为了避免一次击打产生的持续压力或振动，被重复算成多次击打




//已检查多少次  这个变量没有加在结构体，只是在本文件定义成全局变量
// 检测是否完成   0=检测中, 1=已完成不再检测

//==========================读取十环压力、屏蔽无效环并判断击打，更新命中、环数和误击状态========================


/*#############主控制####################*/
uint8_t all_rgb_clear = 0;         //某些状态下是否已经清过旧图案
uint8_t last_big_group_number = 0; //上一次记录的组阶段

//=======================实现正常大小符的待击打、命中、组进度、成绩及误击清灯效果========================

void DAFU_RGB_Control(void)
{
    /* 颜色实时更新*/
    Big_Fu_info[BOARD_NUMBER].Color = Board_Order_info[BOARD_NUMBER].Set_Color;

    //============误击处理==========================
    if (Big_Fu_info[BOARD_NUMBER].hit_wrong) //打到了没亮的地方
    {
        WS_WriteAll_RGB_Frame(0, 0, 0);
        WS_WriteAll_RGB_Rect(0, 0, 0);
        WS_CloseAll_Circle();
        Big_Fu_info[BOARD_NUMBER].hit_wrong = 0;
        Big_Fu_info[BOARD_NUMBER].Hit_LED_state = 0;
        Big_Fu_info[BOARD_NUMBER].Single_Hit_State = 0;
        Big_Fu_info[BOARD_NUMBER].Ring_number = 0;
        return; //直接返回，避免后续的击打显示
    }

    if (Board_Order_info[BOARD_NUMBER].Board_Work == 0) //本板不工作时
    {
        if (Board_Order_info[BOARD_NUMBER].Big_group_number != last_big_group_number)
        {
            all_rgb_clear = 0;

            //Big_Fu_info[BOARD_NUMBER].Ring_number =0;
        }
        last_big_group_number = Board_Order_info[BOARD_NUMBER].Big_group_number;
        if (Board_Order_info[BOARD_NUMBER].Big_group_number != 6)
        {
            WS_WriteAll_RGB_Frame_up(0, 0, 0);
        }
        if (Board_Order_info[BOARD_NUMBER].Small_or_Big == SMALL)
        {
            WS_WriteAll_RGB_Frame(0, 0, 0);
            WS_WriteAll_RGB_Rect(0, 0, 0);
            if (Finish_flag)
                Finish_flag = 0;
            Big_Fu_info[BOARD_NUMBER].Ring_number = 0;
        }
        else if (Board_Order_info[BOARD_NUMBER].Small_or_Big == BIG)
        {
            if (Finish_flag && Board_Order_info[BOARD_NUMBER].Big_group_number < 5)
                Finish_flag = 0;
            if (all_rgb_clear == 0)
            {
                WS_WriteAll_RGB_Frame(0, 0, 0);
                WS_WriteAll_RGB_Rect(0, 0, 0);
                all_rgb_clear = 1;
            }
            Big_Group_number_Display(Board_Order_info[BOARD_NUMBER].Big_group_number,
                                     Dafu_color_set.red, Dafu_color_set.green, Dafu_color_set.blue);
        }

        if (Board_Order_info[BOARD_NUMBER].Big_group_number != 6)
        {
            WS_CloseAll_Circle();
        }

        Big_Fu_info[BOARD_NUMBER].Single_Hit_State = 0;
        Big_Fu_info[BOARD_NUMBER].Hit_LED_state = 0;

        Rings_Key_record.one_ring_record = 0;
        Rings_Key_record.two_ring_record = 0;
        Rings_Key_record.three_ring_record = 0;
        Rings_Key_record.four_ring_record = 0;
        Rings_Key_record.five_ring_record = 0;
        Rings_Key_record.six_ring_record = 0;
        Rings_Key_record.seven_ring_record = 0;
        Rings_Key_record.eight_ring_record = 0;
        Rings_Key_record.nine_ring_record = 0;
        Rings_Key_record.ten_ring_record = 0;
    }

    if (Board_Order_info[BOARD_NUMBER].enable_ready)
    {
        Big_Fu_info[BOARD_NUMBER].hit_wrong = 0;
        Big_Fu_info[BOARD_NUMBER].Hit_LED_state = 0;
        Big_Fu_info[BOARD_NUMBER].Single_Hit_State = 0;
        Big_Fu_info[BOARD_NUMBER].Ring_number = 0;
    }

    /*模式*/
    //选择RGB值
    if (Big_Fu_info[BOARD_NUMBER].Color == BLUE)
    {
        Dafu_color_set.red = 0;
        Dafu_color_set.green = BLUE_GREEN;
        Dafu_color_set.blue = BLUE_NUM;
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
        Dafu_color_set.circle_blue = 0;
    }

    /*模式*/

    /*待击打显示*/
    if (Big_Fu_info[BOARD_NUMBER].Hit_LED_state == NO &&
        Big_Fu_info[BOARD_NUMBER].Single_Hit_State == 0 &&
        Board_Order_info[BOARD_NUMBER].Board_Work == 1)
    {
        all_rgb_clear = 0;

        //生成十字以及2、6、9环图案
        WS_Write_Cross(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                       Dafu_color_set.circle_blue);
        WS_Write_RGB_TWO_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                              Dafu_color_set.circle_blue);
        WS_Write_RGB_SIX_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                              Dafu_color_set.circle_blue);
        WS_Write_RGB_NINE_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                               Dafu_color_set.circle_blue);

        //生成矩形图案
        LED_rectangle_current(Dafu_color_set.red, Dafu_color_set.green, Dafu_color_set.blue);
        WS_WriteAll_RGB_Frame(0, 0, 0); //边框设为黑色
    }

    /*击中显示*/
    if (Big_Fu_info[BOARD_NUMBER].Hit_LED_state == YES &&
        Board_Order_info[BOARD_NUMBER].Board_Work == 1)
    {
        Big_Fu_info[BOARD_NUMBER].Single_Hit_State = YES; //击中状态
        all_rgb_clear = 0;                                //为以后离开工作状态时清图案做准备
    }

    //小符被打中亮第一环
    if (Big_Fu_info[BOARD_NUMBER].Single_Hit_State == YES &&
        Board_Order_info[BOARD_NUMBER].Board_Work &&
        !Board_Order_info[BOARD_NUMBER].Total_ring_number)
    {
        if (Board_Order_info[BOARD_NUMBER].Small_or_Big == BIG)
        {
            WS_CloseAll_RECTANGLE(); //大符清除矩形区域
        }
        //WS_CloseAll_RECTANGLE();
        if (Board_Order_info[BOARD_NUMBER].Small_or_Big == SMALL)
        {

            WS_WriteAll_RGB_REC(Dafu_color_set.red, Dafu_color_set.green, Dafu_color_set.blue);
            WS_WriteAll_RGB_Frame(Dafu_color_set.red, Dafu_color_set.green, Dafu_color_set.blue);
            //shutdown_Rect_2_colume();
        }
//===================依次写入十个环的颜色=========================
#if RING_TRUE == 1
        if (Rings_Key_record.one_ring_record == 1)
        { //不加括号，if 只管一条语句（很大便）
            if (Board_Order_info[BOARD_NUMBER].Small_or_Big == SMALL)
                WS_Write_RGB_ONE_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                                      Dafu_color_set.circle_blue);
            Big_Fu_info[BOARD_NUMBER].Ring_number = 1;
        }
        if (Rings_Key_record.two_ring_record == 1)
        {
            if (Board_Order_info[BOARD_NUMBER].Small_or_Big == SMALL)
                WS_Write_RGB_TWO_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                                      Dafu_color_set.circle_blue);
            Big_Fu_info[BOARD_NUMBER].Ring_number = 2;
        }
        if (Rings_Key_record.three_ring_record == 1)
        {
            if (Board_Order_info[BOARD_NUMBER].Small_or_Big == SMALL)
                WS_Write_RGB_THREE_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                                        Dafu_color_set.circle_blue);
            Big_Fu_info[BOARD_NUMBER].Ring_number = 3;
        }
        if (Rings_Key_record.four_ring_record == 1)
        {
            if (Board_Order_info[BOARD_NUMBER].Small_or_Big == SMALL)
                WS_Write_RGB_FOUR_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                                       Dafu_color_set.circle_blue);
            Big_Fu_info[BOARD_NUMBER].Ring_number = 4;
        }
        if (Rings_Key_record.five_ring_record == 1)
        {
            if (Board_Order_info[BOARD_NUMBER].Small_or_Big == SMALL)
                WS_Write_RGB_FIVE_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                                       Dafu_color_set.circle_blue);
            Big_Fu_info[BOARD_NUMBER].Ring_number = 5;
        }
        if (Rings_Key_record.six_ring_record == 1)
        {
            if (Board_Order_info[BOARD_NUMBER].Small_or_Big == SMALL)
                WS_Write_RGB_SIX_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                                      Dafu_color_set.circle_blue);
            Big_Fu_info[BOARD_NUMBER].Ring_number = 6;
        }
        if (Rings_Key_record.seven_ring_record == 1)
        {
            if (Board_Order_info[BOARD_NUMBER].Small_or_Big == SMALL)
                WS_Write_RGB_SEVEN_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                                        Dafu_color_set.circle_blue);
            Big_Fu_info[BOARD_NUMBER].Ring_number = 7;
        }
        if (Rings_Key_record.eight_ring_record == 1)
        {
            if (Board_Order_info[BOARD_NUMBER].Small_or_Big == SMALL)
                WS_Write_RGB_EIGHT_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                                        Dafu_color_set.circle_blue);
            Big_Fu_info[BOARD_NUMBER].Ring_number = 8;
        }
        if (Rings_Key_record.nine_ring_record == 1)
        {
            if (Board_Order_info[BOARD_NUMBER].Small_or_Big == SMALL)
                WS_Write_RGB_NINE_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                                       Dafu_color_set.circle_blue);
            Big_Fu_info[BOARD_NUMBER].Ring_number = 9;
        }
        if (Rings_Key_record.ten_ring_record == 1)
        {
            if (Board_Order_info[BOARD_NUMBER].Small_or_Big == SMALL)
            {
                WS_Write_RGB_TEN_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                                      Dafu_color_set.circle_blue);
                //						WS_Write_RGB_TEN_RING(Dafu_color_set.circle_red,Dafu_color_set.green,Dafu_color_set.circle_blue);
                //						WS_Write_RGB_EIGHT_RING(Dafu_color_set.circle_red,Dafu_color_set.green,Dafu_color_set.circle_blue);
                //						WS_Write_RGB_SIX_RING(Dafu_color_set.circle_red,Dafu_color_set.green,Dafu_color_set.circle_blue);
                //						WS_Write_RGB_FOUR_RING(Dafu_color_set.circle_red,Dafu_color_set.green,Dafu_color_set.circle_blue);
                //						WS_Write_RGB_TWO_RING(Dafu_color_set.circle_red,Dafu_color_set.green,Dafu_color_set.circle_blue);
            }
            Big_Fu_info[BOARD_NUMBER].Ring_number = 10;
        }
#else
        if (Rings_Key_record.one_ring_record == 1)
        {
            if (Board_Order_info[BOARD_NUMBER].Small_or_Big == SMALL)
                WS_Write_RGB_ONE_RING(Dafu_color_set.circle_red, Dafu_color_set.green,
                                      Dafu_color_set.circle_blue);

            Big_Fu_info[BOARD_NUMBER].Ring_number = 1;
        }
        if (Rings_Key_record.two_ring_record == 1)
        {
            if (Board_Order_info[BOARD_NUMBER].Small_or_Big == SMALL)
                WS_Write_RGB_ONE_RING(Dafu_color_set.circle_red, Dafu_color_set.green,
                                      Dafu_color_set.circle_blue);
            Big_Fu_info[BOARD_NUMBER].Ring_number = 2;
        }
        if (Rings_Key_record.three_ring_record == 1)
        {
            if (Board_Order_info[BOARD_NUMBER].Small_or_Big == SMALL)
                WS_Write_RGB_ONE_RING(Dafu_color_set.circle_red, Dafu_color_set.green,
                                      Dafu_color_set.circle_blue);
            Big_Fu_info[BOARD_NUMBER].Ring_number = 3;
        }
        if (Rings_Key_record.four_ring_record == 1)
        {
            if (Board_Order_info[BOARD_NUMBER].Small_or_Big == SMALL)
                WS_Write_RGB_ONE_RING(Dafu_color_set.circle_red, Dafu_color_set.green,
                                      Dafu_color_set.circle_blue);
            Big_Fu_info[BOARD_NUMBER].Ring_number = 4;
        }
        if (Rings_Key_record.five_ring_record == 1)
        {
            if (Board_Order_info[BOARD_NUMBER].Small_or_Big == SMALL)
                WS_Write_RGB_ONE_RING(Dafu_color_set.circle_red, Dafu_color_set.green,
                                      Dafu_color_set.circle_blue);
            Big_Fu_info[BOARD_NUMBER].Ring_number = 5;
        }
        if (Rings_Key_record.six_ring_record == 1)
        {
            if (Board_Order_info[BOARD_NUMBER].Small_or_Big == SMALL)
                WS_Write_RGB_ONE_RING(Dafu_color_set.circle_red, Dafu_color_set.green,
                                      Dafu_color_set.circle_blue);
            Big_Fu_info[BOARD_NUMBER].Ring_number = 6;
        }
        if (Rings_Key_record.seven_ring_record == 1)
        {
            if (Board_Order_info[BOARD_NUMBER].Small_or_Big == SMALL)
                WS_Write_RGB_ONE_RING(Dafu_color_set.circle_red, Dafu_color_set.green,
                                      Dafu_color_set.circle_blue);
            Big_Fu_info[BOARD_NUMBER].Ring_number = 7;
        }
        if (Rings_Key_record.eight_ring_record == 1)
        {
            if (Board_Order_info[BOARD_NUMBER].Small_or_Big == SMALL)
                WS_Write_RGB_ONE_RING(Dafu_color_set.circle_red, Dafu_color_set.green,
                                      Dafu_color_set.circle_blue);
            Big_Fu_info[BOARD_NUMBER].Ring_number = 8;
        }
        if (Rings_Key_record.nine_ring_record == 1)
        {
            if (Board_Order_info[BOARD_NUMBER].Small_or_Big == SMALL)
                WS_Write_RGB_ONE_RING(Dafu_color_set.circle_red, Dafu_color_set.green,
                                      Dafu_color_set.circle_blue);
            Big_Fu_info[BOARD_NUMBER].Ring_number = 9;
        }
        if (Rings_Key_record.ten_ring_record == 1)
        {
            if (Board_Order_info[BOARD_NUMBER].Small_or_Big == SMALL)
            {
                WS_Write_RGB_ONE_RING(Dafu_color_set.circle_red, Dafu_color_set.green,
                                      Dafu_color_set.circle_blue);
            }
            Big_Fu_info[BOARD_NUMBER].Ring_number = 10;
        }

#endif
    }

    //显示小符环数？？？   执行一次成绩显示
    if (Board_Order_info[BOARD_NUMBER].Total_ring_number &&
        Board_Order_info[BOARD_NUMBER].Board_Work && Big_Fu_info[BOARD_NUMBER].Single_Hit_State &&
        !Finish_flag) //有个完成标志位限制
    {
        WS_CloseAll_Circle();

        WS_Write_RGB_EIGHT_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                                Dafu_color_set.circle_blue);

        //设置矩形区域和上边框颜色，作为成绩显示的背景／配套灯效
        WS_WriteAll_RGB_Rect(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                             Dafu_color_set.circle_blue);
        //shutdown_Rect_2_colume();

        WS_WriteAll_RGB_Frame_up(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                                 Dafu_color_set.circle_blue);

        //开启数字显示时，在矩形灯珠区域绘制成绩数字
        if (DATA_DISPLAY == 1)
        {
            WS_Write_RGB_Figure(Dafu_color_set.red, Dafu_color_set.green, Dafu_color_set.blue,
                                Board_Order_info[BOARD_NUMBER].Total_ring_number);
        }
        Finish_flag = 1;
    }

    //显示大符环数  组阶段为6时，显示结束图案和成绩
    if (Board_Order_info[BOARD_NUMBER].Big_group_number == 6)
    {
        WS_CloseAll_Circle();
        //WS281x_SetPixelColor_RECT(134,Dafu_color_set.circle_red, Dafu_color_set.green, Dafu_color_set.circle_blue);
        WS_Write_RGB_EIGHT_RING(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                                Dafu_color_set.circle_blue);
        //WS_WriteAll_RGB_Rect(Dafu_color_set.circle_red,Dafu_color_set.green,Dafu_color_set.circle_blue );

        WS_WriteAll_RGB_Frame(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                              Dafu_color_set.circle_blue);

        WS_WriteAll_RGB_Frame_up(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                                 Dafu_color_set.circle_blue);
        int8_t last_figure = 0;

        if (last_figure != Board_Order_info[BOARD_NUMBER].Total_ring_number)
        {
            if (DATA_DISPLAY == 1)
            {
                WS_Write_RGB_Figure(Dafu_color_set.red, Dafu_color_set.green, Dafu_color_set.blue,
                                    Board_Order_info[BOARD_NUMBER].Total_ring_number);
            }
            else
            {
                WS_WriteAll_RGB_Rect(Dafu_color_set.circle_red, Dafu_color_set.circle_green,
                                     Dafu_color_set.circle_blue);
            }
            last_figure = Board_Order_info[BOARD_NUMBER].Total_ring_number;
        }
    }
}

/*=======模式4的灯效控制：工作时保持待击打图案，读取并保存最近一次单环得分；但当前真正显示得分数字的代码被注释了*/

// 记住上一次得分（1~10）

//================保持单点训练的待击打图案并保存最近得分，配合释放判断支持反复击打，但当前数字显示被注释。=========================


void Total_Control(void)
{
    Device_mode = Board_Order_info[BOARD_NUMBER].mode;
    switch (Device_mode)
    {
    case 0:
    {
        RGB_Disable();
    }
    break;

    case 1:
    {
        RGB_Test_Control();
    }
    break;

    case 2:
    {
        Target_Test_Control();
    }
    break;

    case 3:
    {
        DAFU_RGB_Control();
    }
    break;

    case 4:
    {
        DAFU_SingleScore_Control();
    }

    default:
        break;
    }
    WS_Load_Circle();
    WS_Load_rectangle();
    WS_Load_frame_up();
    WS_Load_Frame();
}
