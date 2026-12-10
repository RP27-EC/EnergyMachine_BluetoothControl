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

motor_speed_t motor_speed[2];
static volatile uint32_t last_motor_feedback;
static volatile uint8_t motor_feedback_seen;

uint8_t MotorFeedback_IsFresh(void)
{
    if (!motor_feedback_seen)
        return 0;
    uint32_t last = last_motor_feedback;
    return HAL_GetTick() - last <= 500u;
}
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
    speed_pid.kp = 12.0f;
    speed_pid.ki = 0.03f;
    speed_pid.kd = 0.0f;
    //before in the old version,kd=0.015f,but not used in the calculation,so set it to 0.0f
    speed_pid.integral_limit = 5000u;
    speed_pid.output_limit = 12000u;

    MotorSpeedControl_Reset();
}
/* 当前只使用转速反馈；未消费的角度链、电流和附加状态不再保存或计算。 */
void get_motor_measure(motor_speed_t *ptr)
{
    ptr->measured_rpm = (int16_t)(can2_rx_data[2] << 8 | can2_rx_data[3]);
}

void MOTOR_CAN2_RX(uint32_t canId, uint8_t *rxBuf)
{
    if (canId == CAN_3508_ID)
    {
        get_motor_measure(&motor_speed[0]);
        last_motor_feedback = HAL_GetTick();
        motor_feedback_seen = 1;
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

static void pid_calc(pid_t *pid, float measure, float target)
{
    const float error = target - measure;

    pid->pout = pid->kp * error;

    pid->iout += pid->ki * error;
    abs_limit(&pid->iout, pid->integral_limit);

    pid->dout = pid->kd * (error - pid->previous_error);
    pid->previous_error = error;

    pid->pos_out = pid->pout + pid->iout + pid->dout;
    abs_limit(&pid->pos_out, pid->output_limit);
}

int16_t MotorSpeedControl_CalcCurrent(float target_rpm, int16_t measured_rpm)
{
    // 沿用当前电机的控制行为，每轮只计入本轮积分增量。
    //speed_pid.iout = 0.0f;
    pid_calc(&speed_pid, measured_rpm, target_rpm);

    return (int16_t)speed_pid.pos_out;
}
