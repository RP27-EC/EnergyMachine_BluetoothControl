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
} CAN_TxFrameTypeDef;

/*发送给F4的数据*/


extern Big_Fu_info_t Big_Fu_info[5];

uint8_t Board_Tx(uint32_t std, uint8_t *data, char can, uint32_t DL);

#endif
