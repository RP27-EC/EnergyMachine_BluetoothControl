#include <assert.h>
#include <string.h>
#include "../Common/energy_protocol.h"

int main(void)
{
    const uint32_t feedback_ids[5] = {ENERGY_FEEDBACK_ID_1, ENERGY_FEEDBACK_ID_2,
                                      ENERGY_FEEDBACK_ID_3, ENERGY_FEEDBACK_ID_4,
                                      ENERGY_FEEDBACK_ID_5};
    const uint32_t order_ids[5] = {ENERGY_ORDER_ID_1, ENERGY_ORDER_ID_2, ENERGY_ORDER_ID_3,
                                   ENERGY_ORDER_ID_4, ENERGY_ORDER_ID_5};
    assert(ENERGY_RING_MODE_ID == 0x306);
    const uint8_t feedback_bytes[7] = {11, 22, 33, 44, 55, 66, 77};
    const uint8_t order_bytes[8] = {17, 28, 39, 40, 51, 62, 73, 84};
    Big_Fu_info_t feedback = {11, 22, 33, 44, 55, 66, 77};
    Board_Order_info_t order = {17, 28, 39, 40, 51, 62, 73, 84};
    uint8_t buffer[8] = {0};
    Energy_EncodeFeedback(buffer, &feedback);
    assert(memcmp(buffer, feedback_bytes, 7) == 0);
    memset(&feedback, 0, sizeof(feedback));
    Energy_DecodeFeedback(&feedback, feedback_bytes);
    assert(feedback.Color == 11 && feedback.Last_Color == 22 && feedback.Hit_LED_state == 33);
    assert(feedback.Single_Hit_State == 44 && feedback.Ring_number == 55);
    assert(feedback.hit_wrong == 66 && feedback.fb_hitted_so_shutdown == 77);
    Energy_EncodeOrder(buffer, &order);
    assert(memcmp(buffer, order_bytes, 8) == 0);
    memset(&order, 0, sizeof(order));
    Energy_DecodeOrder(&order, order_bytes);
    assert(order.hitted_so_shutdown == 17 && order.enable_ready == 28 && order.Board_Work == 39);
    assert(order.Set_Color == 40 && order.Total_ring_number == 51 && order.Small_or_Big == 62);
    assert(order.mode == 73 && order.Big_group_number == 84);
    assert(ENERGY_BOARD_COUNT == 5 && ENERGY_FEEDBACK_SIZE == 7 && ENERGY_ORDER_SIZE == 8);
    for (unsigned i = 0; i < ENERGY_BOARD_COUNT; ++i)
    {
        assert(Energy_FeedbackId(i) == 0x101 + i);
        assert(Energy_OrderId(i) == 0x301 + i);
        assert(feedback_ids[i] == 0x101 + i);
        assert(order_ids[i] == 0x301 + i);
    }
    return 0;
}
