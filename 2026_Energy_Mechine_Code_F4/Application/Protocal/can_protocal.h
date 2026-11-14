#ifndef __CAN_POTOCAL_H
#define __CAN_POTOCAL_H

/* Includes ------------------------------------------------------------------*/
#include "CAN_receive.h"
#include "CAN_send.h"
#include "Motor.h"

void Board_Info_Tx(void);
void Ring_mode_Tx(uint8_t ring_mode);
/* Exported functions --------------------------------------------------------*/

#endif
