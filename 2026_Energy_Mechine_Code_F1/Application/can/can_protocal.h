/**
 * @file        can_protocal.h
 * @brief       F1板CAN业务协议接口声明。
 * @details     汇总接收与发送模块头文件，声明板间状态初始化和本板反馈发送接口。
 */

#ifndef __CAN_POTOCAL_H
#define __CAN_POTOCAL_H

/* Includes ------------------------------------------------------------------*/
#include "CAN_receive.h"
#include "CAN_send.h"
#include "struct_typedef.h"
#include "string.h"
/* Exported functions --------------------------------------------------------*/

void Board_Order_info_Init(Board_Order_info_t *Order);
void Big_Fu_info_Init(Big_Fu_info_t *Big_Fu);

void Board_Info_Tx(void);
#endif
