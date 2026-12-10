/**
 * @file        CAN_send.c
 * @brief       F1板CAN标准数据帧发送接口实现。
 * @details     Board_Tx 通过调用方指定的 CAN 句柄发送标准数据帧。
 */

#include "CAN_send.h"
#include <string.h>

HAL_StatusTypeDef Board_Tx(CAN_HandleTypeDef *can_handle, uint32_t std_id, const uint8_t *data,
                           uint32_t length)
{
    CAN_TxFrameTypeDef frame = {0};
    uint32_t mailbox;

    if (length > sizeof(frame.data))
        return HAL_ERROR;

    frame.header.StdId = std_id;
    frame.header.IDE = CAN_ID_STD;
    frame.header.RTR = CAN_RTR_DATA;
    frame.header.DLC = length;
    memcpy(frame.data, data, length);

    return HAL_CAN_AddTxMessage(can_handle, &frame.header, frame.data, &mailbox);
}
