#ifndef _RGB_CONTROL_H__
#define _RGB_CONTROL_H__

#include "WS2812.h"
#include "can_protocal.h"
#include "Flag_State.h"
#include "Config.h"
#include "uart_protocal.h"
#include "CAN_receive.h"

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

/* F1 灯效、采样和击打模块共用的灯色及模式状态。 */
extern Dafu_color_set_t Dafu_color_set;
extern uint8_t Device_mode;

void DAFU_RGB_Control(void);
void Total_Control(void);
#endif
