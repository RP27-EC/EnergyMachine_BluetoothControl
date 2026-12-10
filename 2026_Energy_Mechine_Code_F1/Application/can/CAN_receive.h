/**
 * @file        CAN_receive.h
 * @brief       F1板CAN消息ID、控制指令类型及接收接口声明。
 * @details     通过共享协议引入控制指令类型，声明接收缓冲区、状态变量及初始化接口。
 */

#ifndef CAN_RECEIVE_H
#define CAN_RECEIVE_H
#include "struct_typedef.h"
#include "../../../Common/energy_protocol.h"

//五个扇叶的 F1 → F4，  反馈指令id    反馈命中、环数等状态
//F4 → 五个扇叶的 F1，    控制指令id  下发亮灯、工作状态等指令
// 叶片业务 ID 统一定义于 Common/energy_protocol.h，使用 ENERGY_*_ID_* 名称。

/*------------------F1的数据-----------------*/

void CAN1_Init(void);

/* Extern  ------------------------------------------------------------------*/
extern uint8_t can1_rx_data[8];
extern Board_Order_info_t Board_Order_info[5];
extern uint8_t ring_mode;
extern uint8_t can_online;
#endif
