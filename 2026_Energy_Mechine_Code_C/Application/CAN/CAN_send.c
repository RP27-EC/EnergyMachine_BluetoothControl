#include "CAN_send.h"
#include <string.h>

/*
   Ö÷¿ØCan·¢ËÍº¯Êý
*/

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
