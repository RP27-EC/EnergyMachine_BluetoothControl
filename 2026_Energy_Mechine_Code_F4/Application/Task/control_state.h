#ifndef ENERGY_CONTROL_STATE_H
#define ENERGY_CONTROL_STATE_H
#include <stdint.h>
/* Private to Task modules. Tick variables remain in Device_control.h for the RTOS task. */
typedef struct
{
    uint8_t motor_control;
    uint8_t s2_down_now;
    uint8_t s2_down_last;
    float motor_speed;
    float sin_value;
    int8_t change_direction;
    float sin_phase;
    uint8_t prev_big_speed;
    float a_x_1000;
    float a_x_1;
    float w_x_1000;
    float w_x_1;
    float b;
} MotorState;
extern MotorState motor_state;
typedef struct
{
    uint8_t last_time;
    uint8_t last_ring;
    uint8_t display_mode;
    uint8_t Time;
    float Time_big;
    float Time_small;
    uint8_t big_time_running;
    uint8_t big_time_done;
    uint8_t small_time_running;
    uint8_t small_time_done;
    uint8_t last_hit_ring;
} DisplayState;
extern DisplayState display_state;
typedef struct
{
    uint8_t color;
    float First_Ring_number;
    float Second_Ring_number;
    char small_speed;
    char big_speed;
    int8_t Reset;
    int8_t number0_time_reset;
    int8_t number0_time_reset_;
    int8_t number1_time_reset;
    int8_t number1_time_reset_;
    int8_t number2_time_reset;
    int8_t number3_time_reset;
    int8_t number4_time_reset;
    int8_t timeout_enabled;
    int8_t advance_on_hit;
    int8_t dual_target_enabled;
    uint16_t reflash_cnt;
    uint16_t reflash_cntt;
    uint8_t fix_flag;
    uint8_t hit_group_cnt;
    uint8_t hit_cnt;
    uint8_t last_hit_group_cnt;
    uint8_t Total_ring_number;
    uint8_t successed_time;
    uint8_t one_group_finished;
} GameState;
extern GameState game_state;
#endif
