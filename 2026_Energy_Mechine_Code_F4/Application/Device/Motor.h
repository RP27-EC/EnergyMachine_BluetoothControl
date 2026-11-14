#ifndef __MOTOR_H
#define __MOTOR_H

#include "main.h"
#include "CAN_receive.h"

/* 速度控制使用的本地电机反馈，不是 CAN 线上报文结构体。 */
typedef struct
{
    int16_t speed_rpm; // 实际转速，单位 rpm；由反馈帧字节 2、3 解析，供速度 PID 使用
} motor_measure_t;

typedef struct __pid_t
{
    float p;
    float i;
    float d;

    float target;  //目标值
    float measure; //测量值
    float err[3];  //误差

    float pout; //p输出
    float iout; //i输出
    float dout; //d输出

    float pos_out;      //本次位置式输出
    float last_pos_out; //上次输出

    float last_delta_out;

    float max_err;
    float deadband;

    uint32_t MaxOutput;     //输出限幅
    uint32_t IntegralLimit; //积分限幅

} pid_t;

void PID_struct_init(pid_t *pid, uint32_t maxout, uint32_t intergral_limit, float kp, float ki,
                     float kd);

void MOTOR_CAN2_RX(uint32_t canId, uint8_t *rxBuf);
void BOARD_CAN1_RX(uint32_t canId, uint8_t *rxBuf);
void BOARD_CAN2_RX(uint32_t canId, uint8_t *rxBuf);

void get_motor_measure(motor_measure_t *ptr);
void pid_calc(pid_t *pid, float fdb, float ref);
void PID_struct_init(pid_t *pid, uint32_t maxout, uint32_t intergral_limit, float kp, float ki,
                     float kd);

extern pid_t pid_spd[2];
extern motor_measure_t motor_measure[2];
#endif
