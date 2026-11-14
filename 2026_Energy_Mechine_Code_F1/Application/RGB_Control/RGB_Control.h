#ifndef _RGB_CONTROL_H__
#define _RGB_CONTROL_H__

#include "WS2812.h"
#include "can_protocal.h"
#include "Flag_State.h"
#include "Config.h"
#include "uart_protocal.h"
#include "CAN_receive.h"

/* 十环压力快照，保留原 char 类型与判定顺序。 */
typedef struct
{
    char one_ring;   // 第 1 环本轮压力采样，塌陷或坏环屏蔽后为 0，与 pressure 比较判触发
    char two_ring;   // 第 2 环本轮压力采样，塌陷或坏环屏蔽后为 0，与 pressure 比较判触发
    char three_ring; // 第 3 环本轮压力采样，塌陷或坏环屏蔽后为 0，与 pressure 比较判触发
    char four_ring;  // 第 4 环本轮压力采样，塌陷或坏环屏蔽后为 0，与 pressure 比较判触发
    char five_ring;  // 第 5 环本轮压力采样，塌陷或坏环屏蔽后为 0，与 pressure 比较判触发
    char six_ring;   // 第 6 环本轮压力采样，塌陷或坏环屏蔽后为 0，与 pressure 比较判触发
    char seven_ring; // 第 7 环本轮压力采样，塌陷或坏环屏蔽后为 0，与 pressure 比较判触发
    char eight_ring; // 第 8 环本轮压力采样，塌陷或坏环屏蔽后为 0，与 pressure 比较判触发
    char nine_ring;  // 第 9 环本轮压力采样，塌陷或坏环屏蔽后为 0，与 pressure 比较判触发
    char ten_ring;   // 第 10 环本轮压力采样，塌陷或坏环屏蔽后为 0，与 pressure 比较判触发
} Rings_Key_t;

/* 击打触发记录，供测试显示和正常灯效读取。 */
typedef struct
{
    char one_ring_record;   // 第 1 环本轮击打记录：1 已记录、0 未记录；保留相邻环判定和模式清除规则
    char two_ring_record;   // 第 2 环本轮击打记录：1 已记录、0 未记录；保留相邻环判定和模式清除规则
    char three_ring_record; // 第 3 环本轮击打记录：1 已记录、0 未记录；保留相邻环判定和模式清除规则
    char four_ring_record;  // 第 4 环本轮击打记录：1 已记录、0 未记录；保留相邻环判定和模式清除规则
    char five_ring_record;  // 第 5 环本轮击打记录：1 已记录、0 未记录；保留相邻环判定和模式清除规则
    char six_ring_record;   // 第 6 环本轮击打记录：1 已记录、0 未记录；保留相邻环判定和模式清除规则
    char seven_ring_record; // 第 7 环本轮击打记录：1 已记录、0 未记录；保留相邻环判定和模式清除规则
    char eight_ring_record; // 第 8 环本轮击打记录：1 已记录、0 未记录；保留相邻环判定和模式清除规则
    char nine_ring_record;  // 第 9 环本轮击打记录：1 已记录、0 未记录；保留相邻环判定和模式清除规则
    char ten_ring_record; // 第 10 环本轮击打记录：1 已记录、0 未记录；保留相邻环判定和模式清除规则
} Rings_Key_record_t;

/* 十环故障位图，每成员占 1 位，不作为线上报文布局。 */
typedef struct
{
    uint8_t one_ring_broken : 1;   // 第 1 环诊断结果：1 异常并屏蔽、0 未判异常
    uint8_t two_ring_broken : 1;   // 第 2 环诊断结果：1 异常并屏蔽、0 未判异常
    uint8_t three_ring_broken : 1; // 第 3 环诊断结果：1 异常并屏蔽、0 未判异常
    uint8_t four_ring_broken : 1;  // 第 4 环诊断结果：1 异常并屏蔽、0 未判异常
    uint8_t five_ring_broken : 1;  // 第 5 环诊断结果：1 异常并屏蔽、0 未判异常
    uint8_t six_ring_broken : 1;   // 第 6 环诊断结果：1 异常并屏蔽、0 未判异常
    uint8_t seven_ring_broken : 1; // 第 7 环诊断结果：1 异常并屏蔽、0 未判异常
    uint8_t eight_ring_broken : 1; // 第 8 环诊断结果：1 异常并屏蔽、0 未判异常
    uint8_t nine_ring_broken : 1;  // 第 9 环诊断结果：1 异常并屏蔽、0 未判异常
    uint8_t ten_ring_broken : 1;   // 第 10 环诊断结果：1 异常并屏蔽、0 未判异常
} Rings_Broken_t;

/* 普通灯区与圆环灯区的两套 RGB 亮度配置。 */
typedef struct
{
    uint8_t red;          // 普通灯区红色亮度，范围 0～255
    uint8_t green;        // 普通灯区绿色亮度，范围 0～255
    uint8_t blue;         // 普通灯区蓝色亮度，范围 0～255
    uint8_t circle_red;   // 圆环灯区红色亮度，独立配置以补偿传感器遮挡
    uint8_t circle_green; // 圆环灯区绿色亮度，独立于普通灯区
    uint8_t circle_blue;  // 圆环灯区蓝色亮度，独立配置以补偿传感器遮挡
} Dafu_color_set_t;

extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;

void Target_Data_Handle(void);
void DAFU_RGB_Control(void);
void RGB_Test_Control(void);
void Target_Test_Control(void);
void Total_Control(void);
#endif
