#ifndef F1_TARGET_SENSOR_H
#define F1_TARGET_SENSOR_H

#include <stdint.h>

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

/* 十环一次性上电诊断状态，归采样模块私有，不随单次击打复位。 */
typedef struct
{
    uint16_t not_working[10]; // 索引 0～9 对应 1～10 环，累计诊断窗口内超阈值次数，静态初始化为 0
    Rings_Broken_t Rings_Broken;    // 1 表示对应环被判异常；诊断完成时写入，此后将该环采样置 0
    uint16_t not_working_cycle_cnt; // 仅主控在线且诊断未完成时每轮加 1，达到 2500 后结算诊断
    uint8_t
        not_working_detect_done; // 0 继续累计、1 诊断结束；静态初始化为 0，完成后保持 1，不自动重检
} SensorHealthState;

extern Rings_Key_t Rings_Key;
extern uint8_t pressure;

void TargetSensor_Update(void);

#endif
