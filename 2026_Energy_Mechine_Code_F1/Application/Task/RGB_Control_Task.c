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
        //		WS_Write_RGB_ALL_RING(55,55,55);
        //		WS_WriteAll_RGB_Frame_up(55,55,55);
        //DAFU_RGB_Control();
        /*¡¡µ∆≤‚ ‘*/
        //RGB_Test_Control();
        //	WS_CloseAll_FRAME_UP();
        //WS_WriteAll_RGB_Frame_up(0,0,55);

        //	osDelay(100);
        //WS_Write_RGB_ALL_RING(0,0,55);
        //		//WS_Write_RGB_EIGHT_RING(0,55,0);
        //		osDelay(700);
        //WS_WriteAll_RGB_Frame(0,0,55 );
        //		osDelay(100);
        //				WS_WriteAll_RGB_Rect(0,0,55 );

        //WS_WriteAll_RGB_Frame_up(0,0,55 );
        //		Target_Test_Control();
        //		//WS_Write_RGB_ALL_RING(100,0,0);
        //		Big_Group_number_Display(5,0,0,55);
        //		WS_Load_Circle();
        //		WS_Load_rectangle();
        //		WS_Load_frame_up();
        //		WS_Load_Frame();

        /*¡¡µ∆≤‚ ‘*/
        Total_Control();
        //µ„¡¡À˘”–‘≤ª∑µ∆÷ÈΩ¯––ºÏ≤‚
        //WS_Write_RGB_ALL_RING(100,0,0);
        //	WS_WriteAll_RGB_Frame(0,0,255);
        //
        //		WS_Load_Frame();
        osDelay(70);
    }
    /* USER CODE END RGB_Task */
}
