#include "RGB_Control_Task.h"
#include "can_protocal.h"

void RGB_Task(void const *argument)
{
    /* USER CODE BEGIN RGB_Task */
    Board_Order_info_Init(Board_Order_info);
    WS_WriteAll_RGB_Frame(0, 0, 0);
    WS_WriteAll_RGB_REC(0, 0, 0);
    WS_WriteAll_RGB_Frame_up(0, 0, 0);
    WS_CloseAll_Circle();
    //WS_CloseAll_FRAME_UP();
    /* Infinite loop */
    for (;;)
    {

        /*亮灯测试*/
        Total_Control();

        osDelay(70);
    }
    /* USER CODE END RGB_Task */
}
