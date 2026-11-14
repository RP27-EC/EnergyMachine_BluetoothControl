#include "Flag_State.h"

/* 初始化五板指令，只有索引 0 默认工作；按原语义不覆盖 Big_group_number。 */
void Board_Order_info_Init(Board_Order_info_t *Order)
{
    unsigned index;
    for (index = 0; index < ENERGY_BOARD_COUNT; ++index)
    {

        Order[index].hitted_so_shutdown = 0;
        Order[index].enable_ready = 0;
        Order[index].Board_Work = (index == 0);
        Order[index].Total_ring_number = 0;
        Order[index].Set_Color = 0;
        Order[index].Small_or_Big = 0;
        Order[index].mode = 0;
    }
}

/* 逐板清除七个反馈字段，不合并其他模块的运行复位。 */
void Big_Fu_info_Init(Big_Fu_info_t *Big_Fu)
{
    unsigned index;
    for (index = 0; index < ENERGY_BOARD_COUNT; ++index)
    {

        Big_Fu[index].Color = 0;
        Big_Fu[index].Hit_LED_state = 0;
        Big_Fu[index].Last_Color = 0;
        Big_Fu[index].Single_Hit_State = 0;
        Big_Fu[index].Ring_number = 0;
        Big_Fu[index].hit_wrong = 0;
        Big_Fu[index].fb_hitted_so_shutdown = 0;
    }
}
