#ifndef ENERGY_CONTROL_STATE_H
#define ENERGY_CONTROL_STATE_H
#include <stdint.h>
/* F4 Task 模块内部状态*/

/* 电机控制状态由 motor_control.c 持有。 */
typedef struct
{
    uint8_t motor_control;    // 0 停止、1 运行
    uint8_t change_direction; // 0 正转、1 对目标转速取反
    uint8_t prev_big_speed;   // 1 已计算当前大符曲线的初始相位
    float sin_value;
    float sin_phase;
    float a_x_1;
    float w_x_1;
    float b;
} MotorState;

extern MotorState motor_state;

/* 成绩显示状态：由 score_display.c 持有，区分实际累计秒数与已送显的整数值。 */
typedef struct
{
    uint8_t last_time;          // 上次实际送显的秒数；与本轮结果相同则可跳过重复显示，复位清零
    uint8_t last_ring;          // 上次实际送显的环数或成绩；用于抑制重复显示，比赛复位清零
    uint8_t Time;               // 本轮显示秒数，由累计秒数四舍五入并限制为 0～99
    float Time_big;             // 大符从首次有效击打起累计的秒数，按实际任务间隔累加，复位清零
    float Time_small;           // 小符从首次有效击打起累计的秒数，按实际任务间隔累加，复位清零
    uint8_t big_time_running;   // 1 正在累加大符时间、0 停止；首次有效击打置 1，结束或复位清零
    uint8_t big_time_done;      // 1 表示本轮大符计时完成；完成 5 组置 1，复位清零
    uint8_t small_time_running; // 1 正在累加小符时间、0 停止；首次有效击打置 1，结束或复位清零
    uint8_t small_time_done;    // 1 表示本轮小符计时完成；累计 5 次命中置 1，复位清零
    uint8_t last_hit_ring;      // 最近记录的单次环数；进行中或单点训练时显示，复位清零
} DisplayState;

extern DisplayState display_state;

/* 比赛流程状态：由 energy_game.c 持有，蓝牙控制模块会更新模式策略；不作为 CAN 报文发送。 */
typedef struct
{
    uint8_t color; // 蓝牙选择的颜色：0 红、1 蓝；游戏推进时同步给五块叶片

    float First_Ring_number;  // 本组第一个随机目标的环数暂存；组数变化时并入总分后清零
    float Second_Ring_number; // 本组第二个随机目标的环数暂存；单目标时为 0，累计进总分后清零
    char is_small;         // 1 选择小符、0 未选小符；有效小符组合为 is_small=1 且 is_big=0
    char is_big;           // 1 选择大符、0 未选大符；有效大符组合为 is_big=1 且 is_small=0
    int8_t Reset;             // 1 请求比赛复位；连续执行清状态/准备指令，等待计数达到 50 轮后清零
    int8_t
        number0_time_reset; // 随机序列第 1 个目标已处理命中的标志；置 1 后避免重复计次，组切换/复位清零
    int8_t number0_time_reset_; // 双目标中第 2 个目标先命中后，第 1 个也命中时置 1；组切换/复位清零
    int8_t
        number1_time_reset; // 随机序列第 2 个目标已处理命中的标志；置 1 后避免重复计次，组切换/复位清零
    int8_t number1_time_reset_; // 双目标中第 1 个目标先命中后，第 2 个也命中时置 1；组切换/复位清零
    int8_t number2_time_reset;  // 小符随机序列第 3 个目标已计次标志，1 防止重复累计，比赛复位清零
    int8_t number3_time_reset;  // 小符随机序列第 4 个目标已计次标志，1 防止重复累计，比赛复位清零
    int8_t number4_time_reset;  // 小符随机序列第 5 个目标已计次标志，1 防止重复累计，比赛复位清零
    int8_t timeout_enabled;     // 原 test_yes_1：1 允许小符超时检查；该检查还要求 advance_on_hit=1
    int8_t advance_on_hit;      // 原 test_yes_2：1 允许小符命中计次并推进目标，0 用于单点训练
    int8_t dual_target_enabled; // 原 test_yes_3：大符下 1 走双目标流程、0 走单目标流程
    uint16_t reflash_cnt;  // 复用的流程轮数计数器，参与超时和组切换等待；各分支自行清零，不是毫秒
    uint16_t reflash_cntt; // 复位请求持续的累计轮数；达到 50 轮后结束请求，非固定目标时清此计数
    uint8_t fix_flag;      // 1 为灯光测试等固定目标场景，跳过部分超时/随机换目标；离开该场景清零
    uint8_t hit_group_cnt; // 大符已推进的组数；达到 5 结束计时，另加 1 后下发灯效阶段
    uint8_t hit_cnt;       // 小符已累计的目标命中次数；达到 5 结束计时，比赛复位清零
    uint8_t last_hit_group_cnt; // 上一轮大符组数；仅组数变化时累计暂存环数，随后更新该值
    uint8_t Total_ring_number;  // 大符各组累计环数，最终乘 10 再除以 successed_time 生成显示成绩
    uint8_t successed_time; // 大符平均环数的分母；单目标/部分超时分支加 1，双目标完成加 2，复位清零
    uint8_t one_group_finished; // 组完成处理的临时标志；命中关闭目标时置 1，进入等待处理时清零
} GameState;

extern GameState game_state;
#endif
