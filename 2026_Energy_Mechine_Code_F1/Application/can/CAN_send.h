/**
 * @file        CAN_send.h
 * @brief       F1板CAN发送数据类型及发送接口声明。
 * @details     定义CAN发送帧类型和F1上报F4的7字节扇叶状态反馈结构体Big_Fu_info_t，声明反馈数组及Board_Tx发送接口。
 */

#ifndef _CAN_SEND_H
#define _CAN_SEND_H

#include "main.h"
#include "../../../Common/energy_protocol.h"
#include "CAN_receive.h"

typedef struct
{
    CAN_TxHeaderTypeDef header;
    uint8_t data[8];
} CAN_TxFrameTypeDef; //把一帧 CAN 报文的发送头和数据放在一起，方便用一个变量CAN_TxFrameTypeDef frame 组织

/*发送给F4的数据*/

extern Big_Fu_info_t Big_Fu_info[5]; //在共同协议里面的结构体

HAL_StatusTypeDef Board_Tx(CAN_HandleTypeDef *can_handle, uint32_t std_id, const uint8_t *data,
                           uint32_t length);

#endif
