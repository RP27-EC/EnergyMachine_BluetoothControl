/* Shared wire contract. Local runtime state must not be added to these messages. */
#ifndef ENERGY_PROTOCOL_H
#define ENERGY_PROTOCOL_H
#include <stdint.h>
#define ENERGY_BOARD_COUNT 5u
#define ENERGY_FEEDBACK_SIZE 7u
#define ENERGY_ORDER_SIZE 8u
#define ENERGY_RING_MODE_ID 0x306u
#define ENERGY_MODE_DISABLE 0u
#define ENERGY_MODE_RGB_TEST 1u
#define ENERGY_MODE_TARGET_TEST 2u
#define ENERGY_MODE_NORMAL 3u
#define ENERGY_MODE_SINGLE_SCORE 4u
typedef struct
{
    uint8_t hitted_so_shutdown;
    uint8_t enable_ready;
    uint8_t Board_Work;
    uint8_t Set_Color;
    uint8_t Total_ring_number;
    uint8_t Small_or_Big;
    uint8_t mode;
    uint8_t Big_group_number;
} Board_Order_info_t;
typedef struct
{
    uint8_t Color;
    uint8_t Last_Color;
    uint8_t Hit_LED_state;
    uint8_t Single_Hit_State;
    uint8_t Ring_number;
    uint8_t hit_wrong;
    uint8_t fb_hitted_so_shutdown;
} Big_Fu_info_t;
static __inline void Energy_EncodeOrder(uint8_t *data, const Board_Order_info_t *value)
{
    data[0] = value->hitted_so_shutdown;
    data[1] = value->enable_ready;
    data[2] = value->Board_Work;
    data[3] = value->Set_Color;
    data[4] = value->Total_ring_number;
    data[5] = value->Small_or_Big;
    data[6] = value->mode;
    data[7] = value->Big_group_number;
}
static __inline void Energy_DecodeOrder(Board_Order_info_t *value, const uint8_t *data)
{
    value->hitted_so_shutdown = data[0];
    value->enable_ready = data[1];
    value->Board_Work = data[2];
    value->Set_Color = data[3];
    value->Total_ring_number = data[4];
    value->Small_or_Big = data[5];
    value->mode = data[6];
    value->Big_group_number = data[7];
}
static __inline void Energy_EncodeFeedback(uint8_t *data, const Big_Fu_info_t *value)
{
    data[0] = value->Color;
    data[1] = value->Last_Color;
    data[2] = value->Hit_LED_state;
    data[3] = value->Single_Hit_State;
    data[4] = value->Ring_number;
    data[5] = value->hit_wrong;
    data[6] = value->fb_hitted_so_shutdown;
}
static __inline void Energy_DecodeFeedback(Big_Fu_info_t *value, const uint8_t *data)
{
    value->Color = data[0];
    value->Last_Color = data[1];
    value->Hit_LED_state = data[2];
    value->Single_Hit_State = data[3];
    value->Ring_number = data[4];
    value->hit_wrong = data[5];
    value->fb_hitted_so_shutdown = data[6];
}
static __inline uint32_t Energy_FeedbackId(unsigned index)
{
    return 0x101u + index;
}
static __inline uint32_t Energy_OrderId(unsigned index)
{
    return 0x301u + index;
}
#endif
