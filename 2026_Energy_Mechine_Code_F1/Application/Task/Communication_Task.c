#include "Communication_Task.h"

void Communication(void const *argument)
{
    /* USER CODE BEGIN Communication */
    /* Infinite loop */
    Big_Fu_info_Init(Big_Fu_info);
    for (;;)
    {
        Board_Info_Tx();
        //传感器识别检测

        Target_Data_Handle();
        osDelay(2);
    }
    /* USER CODE END Communication */
}
