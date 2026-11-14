/**
 * @file        CAN_send.c
 * @brief       F1板CAN标准数据帧发送接口实现。
 * @details     Board_Tx根据调用方提供的ID、数据和长度组装报文，通过HAL_CAN_AddTxMessage提交发送；当前仅支持通道参数为1。
 */

#include "CAN_send.h"

extern CAN_HandleTypeDef hcan;
uint8_t Board_Tx(uint32_t std, uint8_t *data, char can, uint32_t DL)
{
    uint8_t i = HAL_ERROR;
    /*can == 1：返回 HAL 实际执行的结果。
can != 1：返回 HAL_ERROR，表示这次调用没有成功执行发送。*/
    CAN_TxFrameTypeDef TxMes;
    uint32_t CAN_Tx_Mailbox;

    TxMes.header.IDE = CAN_ID_STD;
    TxMes.header.RTR = CAN_RTR_DATA;
    TxMes.header.DLC = DL;    //
    TxMes.header.StdId = std; //

    TxMes.data[0] = data[0];
    TxMes.data[1] = data[1];
    TxMes.data[2] = data[2];
    TxMes.data[3] = data[3];

    TxMes.data[4] = data[4];
    TxMes.data[5] = data[5];
    TxMes.data[6] = data[6];
    TxMes.data[7] = data[7];

    if (can == 1)
    {
        i = HAL_CAN_AddTxMessage(&hcan, &TxMes.header, TxMes.data, &CAN_Tx_Mailbox);
    }

    //没写完的扩展位（预留开关），不是必要的逻辑。写的人大概是"先留个口子，以后可能用 CAN2 发
    return i;
}
