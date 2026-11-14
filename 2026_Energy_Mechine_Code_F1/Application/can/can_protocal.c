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
#include "main.h"

Big_Fu_info_t Big_Fu_info[5];
uint8_t can_Dafu_data[8];

/************** 信息接收处理 ***************/
/**
 *	@brief	CAN1 接收数据 数据处理
 */

void CAN1_rxDataHandler(uint32_t canId, uint8_t *rxBuf)
{
    Board_RX(canId, can1_rx_data);
}
/************** 信息发送处理 ***************/
/**
 *	@brief	CAN1 发送数据 数据处理
 */

void Board_Info_Tx()
{
    switch (board_number)
    {
    case 0:
        memcpy(can_Dafu_data, &Big_Fu_info[0], 7);
        Board_Tx(CAN_BOARD_ID_1, can_Dafu_data, 1, 0x07);
        break;
    case 1:
        memcpy(can_Dafu_data, &Big_Fu_info[1], 7);
        Board_Tx(CAN_BOARD_ID_2, can_Dafu_data, 1, 0x07);
        break;
    case 2:
        memcpy(can_Dafu_data, &Big_Fu_info[2], 7);
        Board_Tx(CAN_BOARD_ID_3, can_Dafu_data, 1, 0x07);
        break;
    case 3:
        memcpy(can_Dafu_data, &Big_Fu_info[3], 7);
        Board_Tx(CAN_BOARD_ID_4, can_Dafu_data, 1, 0x07);
        break;
    case 4:
        memcpy(can_Dafu_data, &Big_Fu_info[4], 7);
        Board_Tx(CAN_BOARD_ID_5, can_Dafu_data, 1, 0x07);
        break;

    default:
    {
        break;
    }
    }
}
