#include "RGB_Control.h"
#include "Config.h"
typedef struct
{
    uint8_t last_score;
    int8_t first;
    int8_t llast_score;
} SingleScoreState;
static SingleScoreState single_score;

typedef struct
{
    uint16_t not_working[10];
    Rings_Broken_t Rings_Broken;
    uint16_t not_working_cycle_cnt;
    uint8_t not_working_detect_done;
} SensorHealthState;
static SensorHealthState sensor_health;

typedef struct
{
    uint16_t Target_hit_cnt;
    uint8_t last_work;
    uint8_t armed;
    uint16_t release_cnt;
} HitDetectionState;
static HitDetectionState hit_state;

//烧录版本
uint8_t board_number = BOARD_NUMBER;
uint8_t reflash_cnt;
Dafu_color_set_t Dafu_color_set;
Rings_Key_t Rings_Key;
Rings_Key_record_t Rings_Key_record;
uint8_t Device_mode;
uint8_t Finish_flag;
//传感器击打检测压力阈值
uint8_t pressure = PRESSURE;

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

/*读取并处理每环数据*/

//检测击打计数器

//是否已经准备好接受下一次击打，为了避免一次击打产生的持续压力或振动，被重复算成多次击打

#define NOT_WORKING_WINDOW 2500 // 5秒 / 2ms = 2500次采样
#define NOT_WORKING_RATIO 50    // 80%时间压力超标→判定损坏

//已检查多少次  这个变量没有加在结构体，只是在本文件定义成全局变量
// 检测是否完成   0=检测中, 1=已完成不再检测

//==========================读取十环压力、屏蔽无效环并判断击打，更新命中、环数和误击状态========================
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
            { // 此处自增  20次≈100ms(若5ms周期)，可按实际调   连续40次检查都没有压力触发
                hit_state.armed = 1; //允许接受新击打
            }
        }
        else
        {                              // 期间又出现压力触发
            hit_state.release_cnt = 0; // 仍在震动/按压，继续等待释放
        }
    }

    //===================读取每环数据==========================

    Rings_Key.one_ring = Rx_Packet.RxData.ring1;
    Rings_Key.two_ring = Rx_Packet.RxData.ring2;
    Rings_Key.three_ring = Rx_Packet.RxData.ring3;
    Rings_Key.four_ring = Rx_Packet.RxData.ring4;
    Rings_Key.five_ring = Rx_Packet.RxData.ring5;
    Rings_Key.six_ring = Rx_Packet.RxData.ring6;
    Rings_Key.seven_ring = Rx_Packet.RxData.ring7;
    Rings_Key.eight_ring = Rx_Packet.RxData.ring8;
    Rings_Key.nine_ring = Rx_Packet.RxData.ring9;
    Rings_Key.ten_ring = Rx_Packet.RxData.ring10;

    if (ring_mode == 1)
    { //屏蔽1-3环
        Rings_Key.one_ring = 0;
        Rings_Key.two_ring = 0;
        Rings_Key.three_ring = 0;
    }
    else if (ring_mode == 2)
    { //屏蔽1-6环
        Rings_Key.one_ring = 0;
        Rings_Key.two_ring = 0;
        Rings_Key.three_ring = 0;
        Rings_Key.four_ring = 0;
        Rings_Key.five_ring = 0;
        Rings_Key.six_ring = 0;
    }

    // 上电后5s内检测损坏靶环(需等主控在线)
    if (!sensor_health.not_working_detect_done && can_online)
    {
        uint8_t *rings[10] = {
            (uint8_t *)&Rings_Key.one_ring,   (uint8_t *)&Rings_Key.two_ring,
            (uint8_t *)&Rings_Key.three_ring, (uint8_t *)&Rings_Key.four_ring,
            (uint8_t *)&Rings_Key.five_ring,  (uint8_t *)&Rings_Key.six_ring,
            (uint8_t *)&Rings_Key.seven_ring, (uint8_t *)&Rings_Key.eight_ring,
            (uint8_t *)&Rings_Key.nine_ring,  (uint8_t *)&Rings_Key.ten_ring,
        };
        for (uint8_t i = 0; i < 10; i++)
        {
            if (*rings[i] >= pressure)
                sensor_health.not_working[i]++;
        }
        sensor_health.not_working_cycle_cnt++; //不论有没有超标，本次检查次数都加1。

        if (sensor_health.not_working_cycle_cnt >= NOT_WORKING_WINDOW)
        { //任务每轮有 osDelay(2)  2500次 × 约2ms ≈ 5秒
            //2500次检查里超标比例达到50%的环被标记异常
            sensor_health.Rings_Broken.one_ring_broken =
                (sensor_health.not_working[0] >= (NOT_WORKING_WINDOW * NOT_WORKING_RATIO / 100));
            sensor_health.Rings_Broken.two_ring_broken =
                (sensor_health.not_working[1] >= (NOT_WORKING_WINDOW * NOT_WORKING_RATIO / 100));
            sensor_health.Rings_Broken.three_ring_broken =
                (sensor_health.not_working[2] >= (NOT_WORKING_WINDOW * NOT_WORKING_RATIO / 100));
            sensor_health.Rings_Broken.four_ring_broken =
                (sensor_health.not_working[3] >= (NOT_WORKING_WINDOW * NOT_WORKING_RATIO / 100));
            sensor_health.Rings_Broken.five_ring_broken =
                (sensor_health.not_working[4] >= (NOT_WORKING_WINDOW * NOT_WORKING_RATIO / 100));
            sensor_health.Rings_Broken.six_ring_broken =
                (sensor_health.not_working[5] >= (NOT_WORKING_WINDOW * NOT_WORKING_RATIO / 100));
            sensor_health.Rings_Broken.seven_ring_broken =
                (sensor_health.not_working[6] >= (NOT_WORKING_WINDOW * NOT_WORKING_RATIO / 100));
            sensor_health.Rings_Broken.eight_ring_broken =
                (sensor_health.not_working[7] >= (NOT_WORKING_WINDOW * NOT_WORKING_RATIO / 100));
            sensor_health.Rings_Broken.nine_ring_broken =
                (sensor_health.not_working[8] >= (NOT_WORKING_WINDOW * NOT_WORKING_RATIO / 100));
            sensor_health.Rings_Broken.ten_ring_broken =
                (sensor_health.not_working[9] >= (NOT_WORKING_WINDOW * NOT_WORKING_RATIO / 100));
            sensor_health.not_working_detect_done = 1; // 检测完成，不再重检
        }
    }

    // 检测完成后永久清零损坏环
    if (sensor_health.Rings_Broken.one_ring_broken)
        Rings_Key.one_ring = 0;
    if (sensor_health.Rings_Broken.two_ring_broken)
        Rings_Key.two_ring = 0;
    if (sensor_health.Rings_Broken.three_ring_broken)
        Rings_Key.three_ring = 0;
    if (sensor_health.Rings_Broken.four_ring_broken)
        Rings_Key.four_ring = 0;
    if (sensor_health.Rings_Broken.five_ring_broken)
        Rings_Key.five_ring = 0;
    if (sensor_health.Rings_Broken.six_ring_broken)
        Rings_Key.six_ring = 0;
    if (sensor_health.Rings_Broken.seven_ring_broken)
        Rings_Key.seven_ring = 0;
    if (sensor_health.Rings_Broken.eight_ring_broken)
        Rings_Key.eight_ring = 0;
    if (sensor_health.Rings_Broken.nine_ring_broken)
        Rings_Key.nine_ring = 0;
    if (sensor_health.Rings_Broken.ten_ring_broken)
        Rings_Key.ten_ring = 0;

    if (BOARD_NUMBER == BOARD_NUMBER)
    {
        //		    Rings_Key.one_ring = 0; //2，3 号
        //			Rings_Key.two_ring = 0;//号
        //		    Rings_Key.three_ring = 0;//2, 4号
        //			Rings_Key.four_ring = 0;
        //			Rings_Key.five_ring = 0;
        //			Rings_Key.six_ring = 0;//号
        //		Rings_Key.seven_ring = 0;//号
        //			Rings_Key.eight_ring = 0;//号
        //			Rings_Key.nine_ring = 0;
        //			Rings_Key.ten_ring = 0;//号
    }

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
