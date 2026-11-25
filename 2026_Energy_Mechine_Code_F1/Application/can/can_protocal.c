/**
 * @file        can_protocal.c
 * @author      RobotPilots@2020
 * @Version     V1.0
 * @date        9-September-2020
 * @brief       F1与F4之间的CAN业务协议处理。
 * @details     接收时将F4报文转交Board_RX解析；发送时按本板编号，将Big_Fu_info中的7字节状态反馈打包，通过0x101~0x105上报F4。
 */

/* Includes ------------------------------------------------------------------*/
#include "can_protocal.h"
#include "can.h"
#include "main.h"

Big_Fu_info_t Big_Fu_info[5];
uint8_t can_Dafu_data[8];

/************** 信息接收处理 ***************/
/**
 *	@brief	CAN1 接收数据 数据处理
 */

void CAN1_rxDataHandler(uint32_t canId, uint8_t *rxBuf)
{
    // 转交传入的缓冲区地址，不在这里替换成固定全局数组。
    Board_RX(canId, rxBuf);
}
/************** 信息发送处理 ***************/
/**
 *	@brief	CAN1 发送数据 数据处理
 */

void Board_Info_Tx()
{
    // 本机只上报自身板号；非法板号与旧 switch 的 default 一样不发送。
    if (board_number < ENERGY_BOARD_COUNT)
    {
        Energy_EncodeFeedback(can_Dafu_data, &Big_Fu_info[board_number]);
        // F1 的 hcan 句柄绑定 CAN1。
        Board_Tx(&hcan, Energy_FeedbackId(board_number), can_Dafu_data, ENERGY_FEEDBACK_SIZE);
    }
}
