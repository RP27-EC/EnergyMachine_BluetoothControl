#ifndef __MOTOR_H
#define __MOTOR_H

#include "main.h"
#include "CAN_receive.h"

/* 速度控制使用的本地电机反馈，不是 CAN 线上报文结构体。 */
typedef struct
{
    int16_t speed_rpm; // 实际转速，单位 rpm；由反馈帧字节 2、3 解析，供速度 PID 使用
} motor_measure_t;

typedef struct
{
    float kp;
    float ki;
    float kd;
    uint32_t integral_limit; // 积分项限幅
    uint32_t output_limit;   // 电流指令限幅

    float previous_error; // 上一轮误差，供微分项使用
    float pout;
    float iout;
    float dout;
    float pos_out; // 本轮电流指令，限幅后由调用接口取出
} pid_t;

void MotorSpeedControl_Init(void);
void MotorSpeedControl_Reset(void);
int16_t MotorSpeedControl_CalcCurrent(float target_rpm, int16_t measured_rpm);

void MOTOR_CAN2_RX(uint32_t canId, uint8_t *rxBuf);
void BOARD_CAN1_RX(uint32_t canId, uint8_t *rxBuf);
void BOARD_CAN2_RX(uint32_t canId, uint8_t *rxBuf);

void get_motor_measure(motor_measure_t *ptr);

extern motor_measure_t motor_measure[2];
#endif
