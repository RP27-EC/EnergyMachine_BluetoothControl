/**
  ****************************(C) COPYRIGHT 2019 DJI****************************
  * @file       can_receive.c/h
  * @brief      there is CAN interrupt function  to receive motor data,
  *             and CAN send function to send motor current to control motor.
  *             这里是CAN中断接收函数，接收电机数据,CAN发送函数发送电机电流控制电机.
  * @note       
  * @history
  *  Version    Date            Author          Modification
  *  V1.0.0     Dec-26-2018     RM              1. done
  *
  @verbatim
  ==============================================================================

  ==============================================================================
  @endverbatim
  ****************************(C) COPYRIGHT 2019 DJI****************************
  */

#ifndef CAN_RECEIVE_H
#define CAN_RECEIVE_H

#include "main.h"
#include "../../../Common/energy_protocol.h"
#include "rc.h"

#define BOARD_CAN hcan1
#define MOTOR_CAN hcan2

#define OFFLINE_TIME_MAX 25

/* CAN send and receive ID */
typedef enum
{
    CAN_MOTOR_ALL_ID = 0x200,
    CAN_3508_ID = 0x201,
    CAN_SHOOT = 0x207,
} can_msg_id_e;

// 叶片业务 ID 统一定义于 Common/energy_protocol.h，使用 ENERGY_*_ID_* 名称。

typedef struct
{
    uint8_t offline_cnt_max;
    uint8_t offline_cnt;
    uint8_t status;
} motor_info_t;

// 预留叶片离线检测：尚未实现计数与超时判定，和 F1 一样暂不启用。
// typedef struct
// {
//     uint8_t B1_offline_cnt;
//     uint8_t B2_offline_cnt;
//     uint8_t B3_offline_cnt;
//     uint8_t B4_offline_cnt;
//     uint8_t B5_offline_cnt;
//     uint8_t offline_cnt_max;
//     uint8_t status;
// } Board_info_t;

/*发送给F1的数据*/
//发送给F1

/*发送给F4的数据*/

typedef struct
{
    CAN_TxHeaderTypeDef header;
    uint8_t data[8];
} CAN_TxFrameTypeDef;

void CAN1_Init(void);
void CAN2_Init(void);

void CAN_cmd_motor(int16_t motor1, int16_t motor2, int16_t motor3, int16_t motor4);
/* Extern  ------------------------------------------------------------------*/

extern motor_info_t motor_info;
// extern Board_info_t Board_info;
extern Board_Order_info_t Board_Order_info[5];
extern Big_Fu_info_t Big_Fu_info[5];

extern uint8_t can1_rx_data[8];
extern uint8_t can2_rx_data[8];
extern CAN_HandleTypeDef hcan1;
extern CAN_HandleTypeDef hcan2;

#endif
