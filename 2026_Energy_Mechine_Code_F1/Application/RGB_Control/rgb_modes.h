#ifndef F1_RGB_MODES_H
#define F1_RGB_MODES_H

#include <stdint.h>

/* 单点训练灯效私有缓存；各成员复位条件不同，不能简单合并清零。 */
typedef struct
{
    uint8_t last_score; // 单点训练最近有效环数；误击或停止工作时清零，采到 1～10 环时更新
    int8_t first; // 0 尚未首次绘制、1 已绘制；首次进入单点训练置 1，保留原逻辑不在模式切换时复位
    int8_t llast_score; // 上次处理的训练成绩；成绩变化时更新，不随 last_score 的清零自动清零
} SingleScoreState;

void RGB_Test_Control(void);

//This Function Is No Use
void Target_Test_Control(void);

void DAFU_SingleScore_Control(void);

#endif
