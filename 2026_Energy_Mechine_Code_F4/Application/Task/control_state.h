#ifndef ENERGY_CONTROL_STATE_H
#define ENERGY_CONTROL_STATE_H
#include <stdint.h>
/* F4 Task 模块内部状态，不直接发送 CAN。
 * usTms、cnt_ms 仍通过 Device_control.h 暴露并由默认任务更新。
 * 保留已有跨模块读写，不表示已经建立线程同步保护。 */
typedef struct
{
    uint8_t motor_control;   // 电机启停开关
    uint8_t s2_down_now;     // 本轮右拨杆状态
    uint8_t s2_down_last;    // 上一轮右拨杆状态，用于识别切换沿
    float motor_speed;       // 目标转速，单位 rpm
    float sin_value;         // 当前正弦值
    int8_t change_direction; // 旋转方向标志
    float sin_phase;         // 进入大符时的相位偏移，用于衔接当前转速
    uint8_t prev_big_speed;  // 上一轮是否大符，避免反复计算相位
    float a_x_1000;          // 幅值的千倍随机参数
    float a_x_1;             // 曲线幅值
    float w_x_1000;          // 角频率的千倍随机参数
    float w_x_1;             // 曲线角频率
    float b;                 // 曲线基值，按 2.09 减幅值计算
} MotorState;
extern MotorState motor_state;
typedef struct
{
    uint8_t last_time;          // 上次送显示驱动的时间
    uint8_t last_ring;          // 上次送显示驱动的环数
    uint8_t Time;               // 四舍五入并限于 0～99 的显示时间
    float Time_big;             // 大符累计用时，单位秒
    float Time_small;           // 小符累计用时，单位秒
    uint8_t big_time_running;   // 大符正在计时
    uint8_t big_time_done;      // 大符计时结束
    uint8_t small_time_running; // 小符正在计时
    uint8_t small_time_done;    // 小符计时结束
    uint8_t last_hit_ring;      // 最近一次记录的击打环数
} DisplayState;
extern DisplayState display_state;
typedef struct
{
    uint8_t color;              // 遥控选择的颜色
    float First_Ring_number;    // 本组第一个目标的环数暂存
    float Second_Ring_number;   // 本组第二个目标的环数暂存
    char small_speed;           // 小符标志，保留原双标志组合判断
    char big_speed;             // 大符标志
    int8_t Reset;               // 比赛复位请求，复位流程持续若干轮
    int8_t number0_time_reset;  // 随机目标索引 0 的命中/计时阶段标志
    int8_t number0_time_reset_; // 双目标交叉命中时索引 0 的阶段锁存
    int8_t number1_time_reset;  // 随机目标索引 1 的命中/计时阶段标志
    int8_t number1_time_reset_; // 双目标交叉命中时索引 1 的阶段锁存
    int8_t number2_time_reset;  // 小符第 3 个目标已计入命中的锁存
    int8_t number3_time_reset;  // 小符第 4 个目标已计入命中的锁存
    int8_t number4_time_reset;  // 小符第 5 个目标已计入命中的锁存
    int8_t timeout_enabled;     // 原 test_yes_1，小符超时判定开关
    int8_t advance_on_hit;      // 原 test_yes_2，命中后推进下一目标的开关
    int8_t dual_target_enabled; // 原 test_yes_3，大符双目标开关，0 走单目标
    uint16_t reflash_cnt;       // 组切换等流程累计轮数，不是毫秒
    uint16_t reflash_cntt;      // 复位等待累计轮数
    uint8_t fix_flag;           // 灯光检测等固定目标场景标志
    uint8_t hit_group_cnt;      // 已推进的大符组数
    uint8_t hit_cnt;            // 已累计的小符命中次数
    uint8_t last_hit_group_cnt; // 上一轮组数，避免同组成绩重复累计
    uint8_t Total_ring_number;  // 累计环数，最终按模式生成显示成绩
    uint8_t successed_time;     // 用于大符平均环数计算的累计次数
    uint8_t one_group_finished; // 当前组结束处理的阶段锁存
} GameState;
extern GameState game_state;
#endif
