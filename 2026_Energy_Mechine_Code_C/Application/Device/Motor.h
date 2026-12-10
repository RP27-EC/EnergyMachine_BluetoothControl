#ifndef __MOTOR_H
#define __MOTOR_H

#include "main.h"
#include "CAN_receive.h"

/* 速度控制使用的本地电机转速，CAN 反馈只更新实际转速。 */
typedef struct
{
    float target_rpm;     // 控制任务计算，传给 PID 前应用转向
    volatile int16_t measured_rpm; // CAN2 反馈转速，由报文字节 2、3 解析
} motor_speed_t;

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

uint8_t MotorFeedback_IsFresh(void);
void MotorSpeedControl_Init(void);
void MotorSpeedControl_Reset(void);
int16_t MotorSpeedControl_CalcCurrent(float target_rpm, int16_t measured_rpm);

void MOTOR_CAN2_RX(uint32_t canId, uint8_t *rxBuf);
void BOARD_CAN1_RX(uint32_t canId, uint8_t *rxBuf);
void BOARD_CAN2_RX(uint32_t canId, uint8_t *rxBuf);

void get_motor_measure(motor_speed_t *ptr);

extern motor_speed_t motor_speed[2];
#endif
