/**
 * @file energy_protocol.h
 * @brief F1 叶片板与 F4 主控共用的 CAN 线上协议。
 * 指令为 8 字节，反馈为 7 字节，字段顺序由编解码函数固定。
 * 本地诊断、计时状态不直接追加进报文；协议扩展需同时协调两端。
 */
#ifndef ENERGY_PROTOCOL_H
#define ENERGY_PROTOCOL_H
#include <stdint.h>
#define ENERGY_BOARD_COUNT 5u
#define ENERGY_FEEDBACK_SIZE 7u
#define ENERGY_ORDER_SIZE 8u
#define ENERGY_RING_MODE_OFFSET 0u // Byte index in the 0x306 payload
#define ENERGY_MODE_DISABLE 0u
#define ENERGY_MODE_RGB_TEST 1u
#define ENERGY_MODE_TARGET_TEST 2u
#define ENERGY_MODE_NORMAL 3u
#define ENERGY_MODE_SINGLE_SCORE 4u

/* 叶片业务 CAN ID：F1、F4 共用，收发两端不得另行定义数值。 */
typedef enum
{
    /* F1 → F4：五片叶片的命中、环数等状态反馈。 */
    ENERGY_FEEDBACK_ID_1 = 0x101,
    ENERGY_FEEDBACK_ID_2 = 0x102,
    ENERGY_FEEDBACK_ID_3 = 0x103,
    ENERGY_FEEDBACK_ID_4 = 0x104,
    ENERGY_FEEDBACK_ID_5 = 0x105,

    /* F4 → F1：五片叶片的工作、颜色、模式和成绩指令。 */
    ENERGY_ORDER_ID_1 = 0x301,
    ENERGY_ORDER_ID_2 = 0x302,
    ENERGY_ORDER_ID_3 = 0x303,
    ENERGY_ORDER_ID_4 = 0x304,
    ENERGY_ORDER_ID_5 = 0x305,

    ENERGY_RING_MODE_ID = 0x306, // F4 → F1：环屏蔽模式
} EnergyCanId;
typedef struct
{
    uint8_t hitted_so_shutdown; // 主控下发的击中后关闭字段
    uint8_t enable_ready;       // 清除命中、误击和环数的准备指令
    uint8_t Board_Work;         // 本叶片工作标志
    uint8_t Set_Color;          // 主控指定的颜色
    uint8_t Total_ring_number;  // 显示成绩：小符总环数，大符平均环数乘 10
    uint8_t Small_or_Big;       // 0 小符，1 大符
    uint8_t mode;               // 0 关闭、1 灯光测试、2 传感器测试、3 正常、4 单点训练
    uint8_t Big_group_number;   // 大符显示阶段，阶段 6 为结束显示
} Board_Order_info_t;
typedef struct
{
    uint8_t Color;                 // 当前颜色，0 红色、1 蓝色
    uint8_t Last_Color;            // 历史颜色反馈字段，保留原协议位置
    uint8_t Hit_LED_state;         // 本轮命中状态，供灯效和 F4 判断
    uint8_t Single_Hit_State;      // 本叶片命中后的显示状态
    uint8_t Ring_number;           // 本叶片记录的环数
    uint8_t hit_wrong;             // 误击标志，由业务处理后清除
    uint8_t fb_hitted_so_shutdown; // 击中后关闭反馈字段，保留原协议位置
} Big_Fu_info_t;
/* F4 按字段编码 8 字节指令；调用者保证 data 容量。 */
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
/* F1 从 data 读取 8 字节指令；data 只读，value 接收结果，调用者保证长度。 */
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
/* F1 按字段编码 7 字节反馈，不依赖结构体内存对齐。 */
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
/* F4 从传入 data 读取 7 字节反馈，不隐式读取全局接收数组。 */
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
/* 索引 0～4 映射到反馈 ID 0x101～0x105；调用者保证索引有效。 */
static __inline uint32_t Energy_FeedbackId(unsigned index)
{
    static const uint32_t ids[ENERGY_BOARD_COUNT] = {ENERGY_FEEDBACK_ID_1, ENERGY_FEEDBACK_ID_2,
                                                     ENERGY_FEEDBACK_ID_3, ENERGY_FEEDBACK_ID_4,
                                                     ENERGY_FEEDBACK_ID_5};
    return ids[index];
}
/* 索引 0～4 映射到指令 ID 0x301～0x305；调用者保证索引有效。 */
static __inline uint32_t Energy_OrderId(unsigned index)
{
    static const uint32_t ids[ENERGY_BOARD_COUNT] = {ENERGY_ORDER_ID_1, ENERGY_ORDER_ID_2,
                                                     ENERGY_ORDER_ID_3, ENERGY_ORDER_ID_4,
                                                     ENERGY_ORDER_ID_5};
    return ids[index];
}
#endif
