/**
 * @file        can_protocal.h
 * @brief       F1板CAN业务协议接口声明。
 * @details     汇总接收与发送模块头文件，声明接收分发接口Board_RX和本板反馈发送接口Board_Info_Tx。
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

void CAN1_rxDataHandler(uint32_t canId, uint8_t *rxBuf);
void Board_RX(uint32_t ID, uint8_t *data);

void Board_Info_Tx(void);
#endif
