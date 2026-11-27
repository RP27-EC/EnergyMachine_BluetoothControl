/********************************************************************************
  * @file		Motor.c
	* @author    RobotPilots@2022
  * @version		V1.0.0
  * @date			
  * @brief   		
  *******************************************************************************/

#include "Motor.h"

static pid_t speed_pid;

#define ABS(x) ((x > 0) ? (x) : (-x))

motor_measure_t motor_measure[2];
static CAN_TxHeaderTypeDef motor_tx_message;
static uint8_t motor_can_send_data[8];

void abs_limit(float *a, float ABS_MAX)
{
    if (*a > ABS_MAX)
        *a = ABS_MAX;
    if (*a < -ABS_MAX)
        *a = -ABS_MAX;
}

void MotorSpeedControl_Reset(void)
{
    speed_pid.pout = 0.0f;
    speed_pid.iout = 0.0f;
    speed_pid.dout = 0.0f;
    speed_pid.pos_out = 0.0f;
}

void MotorSpeedControl_Init(void)
{
    speed_pid.params.kp = 18.0f;
    speed_pid.params.ki = 0.2f;
    speed_pid.params.kd = 0.0f;
    speed_pid.params.integral_limit = 5000u;
    speed_pid.params.output_limit = 12000u;

    MotorSpeedControl_Reset();
}
/* 当前只使用转速反馈；未消费的角度链、电流和附加状态不再保存或计算。 */
void get_motor_measure(motor_measure_t *ptr)
{
    ptr->speed_rpm = (int16_t)(can2_rx_data[2] << 8 | can2_rx_data[3]);
}

void MOTOR_CAN2_RX(uint32_t canId, uint8_t *rxBuf)
{
    motor_info.offline_cnt_max = OFFLINE_TIME_MAX;
    switch (canId)
    {
    case CAN_3508_ID:
    {
        get_motor_measure(&motor_measure[0]);
        motor_info.offline_cnt = 0;
        break;
    }

    default:
    {
        break;
    }
    }
}

void CAN_cmd_motor(int16_t motor1, int16_t motor2, int16_t motor3, int16_t motor4)
{
    uint32_t send_mail_box;
    motor_tx_message.StdId = CAN_MOTOR_ALL_ID;
    motor_tx_message.IDE = CAN_ID_STD;
    motor_tx_message.RTR = CAN_RTR_DATA;
    motor_tx_message.DLC = 0x08;
    motor_can_send_data[0] = motor1 >> 8;
    motor_can_send_data[1] = motor1;
    motor_can_send_data[2] = motor2 >> 8;
    motor_can_send_data[3] = motor2;
    motor_can_send_data[4] = motor3 >> 8;
    motor_can_send_data[5] = motor3;
    motor_can_send_data[6] = motor4 >> 8;
    motor_can_send_data[7] = motor4;

    HAL_CAN_AddTxMessage(&MOTOR_CAN, &motor_tx_message, motor_can_send_data, &send_mail_box);
}

/*
	底盘PID（速度环）
*/
static void pid_calc(pid_t *pid, float measure, float target)
{

    pid->measure = measure; //measure
    pid->target = target;
    pid->err[1] = pid->err[2];
    pid->err[2] = target - measure; //target- measure

    pid->pout = pid->params.kp * pid->err[2];  //kp*err
    pid->iout += pid->params.ki * pid->err[2]; //ki*err
    abs_limit(&pid->iout, pid->params.integral_limit);
    pid->dout = pid->params.kd * (pid->err[2] - pid->err[1]);

    pid->pos_out = pid->pout + pid->iout + pid->dout;
    abs_limit(&pid->pos_out, pid->params.output_limit);
    pid->last_pos_out = pid->pos_out; //update last time
}

int16_t MotorSpeedControl_CalcCurrent(float target_rpm, int16_t measured_rpm)
{
    // 沿用当前电机的控制行为，每轮只计入本轮积分增量。
    speed_pid.iout = 0.0f;
    pid_calc(&speed_pid, measured_rpm, target_rpm);

    return (int16_t)speed_pid.pos_out;
}
