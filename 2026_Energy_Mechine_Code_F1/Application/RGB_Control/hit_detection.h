#ifndef F1_HIT_DETECTION_H
#define F1_HIT_DETECTION_H

#include <stdint.h>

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

/* 击打判定私有状态，保存于通信任务两次调用之间，不发送给 F4。 */
typedef struct
{
    uint16_t Target_hit_cnt;
    // 处理轮数--------------------------------------------命中进入判定时置 1，部分误击分支清零，每轮末尾加 1；阈值 200 不是毫秒

    uint8_t last_work;
    // 上一轮 Board_Work----------------当前从 0 变 1 时清 armed 和 release_cnt，每轮末尾更新

    uint8_t armed;
    //现在允不允许接收下一次击打 0 等待释放、1 允许新击打---------连续无压力达 40 轮80ms置 1，激活或有效击打后清零

    uint16_t release_cnt;
    // 连续无压力轮数----------------仍有压力、叶片激活或有效击打时清零，达到 40 后允许击打

} HitDetectionState;

extern Rings_Key_record_t Rings_Key_record;

void Target_Data_Handle(void);

#endif
