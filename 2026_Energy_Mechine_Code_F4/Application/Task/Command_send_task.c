#include "Command_send_task.h"
#include "CAN_receive.h"
#include "can_protocal.h"
#include "Device_control.h"
void Command_send(void const *argument)
{
    /* USER CODE BEGIN Command_send */
    /* Infinite loop */
    for (;;)
    {
        Board_Info_Tx();
        Ring_mode_Tx(ring_mode);
        osDelay(1);
    }
    /* USER CODE END Command_send */
}
