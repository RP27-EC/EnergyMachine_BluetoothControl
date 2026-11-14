/**
 * @file target_sensor.c
 * @brief 十环采样、塌陷屏蔽、故障统计与坏环屏蔽。
 */
#include "rgb_state.h"
#define NOT_WORKING_WINDOW 2500 // 5秒 / 2ms = 2500次采样
#define NOT_WORKING_RATIO 50    // 窗口内至少 50% 的采样超阈值时判异常
/* 十环一次性上电诊断状态，归采样模块私有，不随单次击打复位。 */
typedef struct
{
    uint16_t not_working[10]; // 索引 0～9 对应 1～10 环，累计诊断窗口内超阈值次数，静态初始化为 0
    Rings_Broken_t Rings_Broken;    // 1 表示对应环被判异常；诊断完成时写入，此后将该环采样置 0
    uint16_t not_working_cycle_cnt; // 仅主控在线且诊断未完成时每轮加 1，达到 2500 后结算诊断
    uint8_t
        not_working_detect_done; // 0 继续累计、1 诊断结束；静态初始化为 0，完成后保持 1，不自动重检
} SensorHealthState;
static SensorHealthState sensor_health;
Rings_Key_t Rings_Key;
uint8_t pressure = PRESSURE;
/* 读取串口十环采样，先应用塌陷配置，再统计故障和屏蔽坏环；结果写入 Rings_Key。 */
void TargetSensor_Update(void)
{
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

    // 主控在线后累计 2500 轮；任务约 2ms 一轮，窗口约 5 秒，实际受调度影响。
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
}
