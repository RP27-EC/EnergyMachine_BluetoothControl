#include "Flag_State.h"

void Board_Order_info_Init(Board_Order_info_t *Order)
{
    Order[0].hitted_so_shutdown = 0;
    Order[0].enable_ready = 0;
    Order[0].Board_Work = 1;
    Order[0].Total_ring_number = 0;
    Order[0].Set_Color = 0;
    Order[0].Small_or_Big = 0;
    Order[0].mode = 0;

    Order[1].hitted_so_shutdown = 0;
    Order[1].enable_ready = 0;
    Order[1].Board_Work = 0;
    Order[1].Total_ring_number = 0;
    Order[1].Set_Color = 0;
    Order[1].Small_or_Big = 0;
    Order[1].mode = 0;

    Order[2].hitted_so_shutdown = 0;
    Order[2].enable_ready = 0;
    Order[2].Board_Work = 0;
    Order[2].Total_ring_number = 0;
    Order[2].Set_Color = 0;
    Order[2].Small_or_Big = 0;
    Order[2].mode = 0;

    Order[3].hitted_so_shutdown = 0;
    Order[3].enable_ready = 0;
    Order[3].Board_Work = 0;
    Order[3].Total_ring_number = 0;
    Order[3].Set_Color = 0;
    Order[3].Small_or_Big = 0;
    Order[3].mode = 0;

    Order[4].hitted_so_shutdown = 0;
    Order[4].enable_ready = 0;
    Order[4].Board_Work = 0;
    Order[4].Total_ring_number = 0;
    Order[4].Set_Color = 0;
    Order[4].Small_or_Big = 0;
    Order[4].mode = 0;
}

void Big_Fu_info_Init(Big_Fu_info_t *Big_Fu)
{
    Big_Fu[0].Color = 0;
    Big_Fu[0].Hit_LED_state = 0;
    Big_Fu[0].Last_Color = 0;
    Big_Fu[0].Single_Hit_State = 0;
    Big_Fu[0].Ring_number = 0;
    Big_Fu[0].hit_wrong = 0;
    Big_Fu[0].fb_hitted_so_shutdown = 0;

    Big_Fu[1].Color = 0;
    Big_Fu[1].Hit_LED_state = 0;
    Big_Fu[1].Last_Color = 0;
    Big_Fu[1].Single_Hit_State = 0;
    Big_Fu[1].Ring_number = 0;
    Big_Fu[1].hit_wrong = 0;
    Big_Fu[1].fb_hitted_so_shutdown = 0;

    Big_Fu[2].Color = 0;
    Big_Fu[2].Hit_LED_state = 0;
    Big_Fu[2].Last_Color = 0;
    Big_Fu[2].Single_Hit_State = 0;
    Big_Fu[2].Ring_number = 0;
    Big_Fu[2].hit_wrong = 0;
    Big_Fu[2].fb_hitted_so_shutdown = 0;

    Big_Fu[3].Color = 0;
    Big_Fu[3].Hit_LED_state = 0;
    Big_Fu[3].Last_Color = 0;
    Big_Fu[3].Single_Hit_State = 0;
    Big_Fu[3].Ring_number = 0;
    Big_Fu[3].hit_wrong = 0;
    Big_Fu[3].fb_hitted_so_shutdown = 0;

    Big_Fu[4].Color = 0;
    Big_Fu[4].Hit_LED_state = 0;
    Big_Fu[4].Last_Color = 0;
    Big_Fu[4].Single_Hit_State = 0;
    Big_Fu[4].Ring_number = 0;
    Big_Fu[4].hit_wrong = 0;
    Big_Fu[4].fb_hitted_so_shutdown = 0;
}
