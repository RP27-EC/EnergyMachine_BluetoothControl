#ifndef _RGB_CONTROL_H__
#define _RGB_CONTROL_H__

#include "WS2812.h"
#include "can_protocal.h"
#include "Flag_State.h"
#include "Config.h"
#include "uart_protocal.h"
#include "CAN_receive.h"

typedef struct
{
    char one_ring;
    char two_ring;
    char three_ring;
    char four_ring;
    char five_ring;
    char six_ring;
    char seven_ring;
    char eight_ring;
    char nine_ring;
    char ten_ring;
} Rings_Key_t;

typedef struct
{
    char one_ring_record;
    char two_ring_record;
    char three_ring_record;
    char four_ring_record;
    char five_ring_record;
    char six_ring_record;
    char seven_ring_record;
    char eight_ring_record;
    char nine_ring_record;
    char ten_ring_record;
} Rings_Key_record_t;

typedef struct
{
    uint8_t one_ring_broken : 1;
    uint8_t two_ring_broken : 1;
    uint8_t three_ring_broken : 1;
    uint8_t four_ring_broken : 1;
    uint8_t five_ring_broken : 1;
    uint8_t six_ring_broken : 1;
    uint8_t seven_ring_broken : 1;
    uint8_t eight_ring_broken : 1;
    uint8_t nine_ring_broken : 1;
    uint8_t ten_ring_broken : 1;
} Rings_Broken_t;

typedef struct
{
    uint8_t red;
    uint8_t green;
    uint8_t blue;
    uint8_t circle_red;
    uint8_t circle_green;
    uint8_t circle_blue;
} Dafu_color_set_t;

extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;

void Target_Data_Handle(void);
void DAFU_RGB_Control(void);
void RGB_Test_Control(void);
void Target_Test_Control(void);
void Total_Control(void);
#endif
