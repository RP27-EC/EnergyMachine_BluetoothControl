#ifndef __CAN_POTOCAL_H
#define __CAN_POTOCAL_H

/* Includes ------------------------------------------------------------------*/
#include "CAN_receive.h"
#include "CAN_send.h"
#include "Motor.h"

void CAN1_rxDataHandler(uint32_t canId, uint8_t *rxBuf);
void CAN2_rxDataHandler(uint32_t canId, uint8_t *rxBuf);
void Board_Info_Tx(void);
void Ring_mode_Tx(uint8_t ring_mode);
/* Exported functions --------------------------------------------------------*/

#endif
