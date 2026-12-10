#ifndef _CAN_SEND_H
#define _CAN_SEND_H

#include "main.h"
#include "CAN_receive.h"

HAL_StatusTypeDef Board_Tx(CAN_HandleTypeDef *can_handle, uint32_t std_id, const uint8_t *data,
                           uint32_t length);

#endif
