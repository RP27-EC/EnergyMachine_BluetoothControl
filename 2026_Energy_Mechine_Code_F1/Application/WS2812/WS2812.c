/*@brief:
把“哪些灯珠显示什么颜色”转换成PWM波形缓冲，
再通过DMA送给定时器，输出到灯带，形成圆环、十字、流动箭头和数字等图案。
*/

#include "WS2812.h"
extern DMA_HandleTypeDef hdma_tim1_ch1;
extern DMA_HandleTypeDef hdma_tim1_ch2;
extern DMA_HandleTypeDef hdma_tim2_ch1;
extern DMA_HandleTypeDef hdma_tim2_ch2_ch4;
extern DMA_HandleTypeDef hdma_tim3_ch1_trig;
extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;

//哪些位置亮，画出来是什么形状

int16_t send_Buf_rectangle[NUM_REC];
int16_t send_Buf_move_rectangle = 0;
int16_t cnt_time_rectangle = 0;
int16_t Led_bite_cnt_rectangle = 0;

int16_t send_Buf_frame_up[NUM_FRAME_UP];
int16_t send_Buf_move_frame_up = 0;
int16_t cnt_time_frame_up = 0;
int16_t Led_bite_cnt_frame_up = 0;

int16_t send_Buf_Circle[NUM_CIRCLE];
int16_t send_Buf_move_Circle = 0;
int16_t cnt_time_Circle = 0;
int16_t Led_bite_cnt_Circle = 0;

int16_t send_Buf_frame[NUM_FRAME];
int16_t send_Buf_move_frame = 0;
int16_t cnt_time_frame = 0;
int16_t Led_bite_cnt_frame = 0;

/*
   DMA PWM 
   开启函数
*/

void WS_Load_rectangle(void) //PA8
{

    HAL_TIM_PWM_Start_DMA(&htim1, TIM_CHANNEL_1, (uint32_t *)send_Buf_rectangle, NUM_REC);
}
void WS_Load_frame_up(void) //PC6
{
    HAL_TIM_PWM_Start_DMA(&htim3, TIM_CHANNEL_1, (uint32_t *)send_Buf_frame_up, NUM_FRAME_UP);
}

void WS_Load_Circle(void)
{
    HAL_TIM_PWM_Start_DMA(&htim2, TIM_CHANNEL_2, (uint32_t *)send_Buf_Circle, NUM_CIRCLE);
}

void WS_Load_Frame(void) //PA9
{
    HAL_TIM_PWM_Start_DMA(&htim1, TIM_CHANNEL_2, (uint32_t *)send_Buf_frame, NUM_FRAME);
}

/********************	 LED关闭函数   ***********************/

/*
	 关闭PCB上边框函数
*/
void WS_CloseAll_FRAME_UP(void)
{
    uint16_t i;
    for (i = 0; i < PIXEL_NUM_FRAME_UP * 24; i++)
        send_Buf_frame_up[i] = WS0; // 写入逻辑0的占空比
    for (i = PIXEL_NUM_FRAME_UP * 24; i < NUM_FRAME_UP; i++)
        send_Buf_frame_up[i] = 0; // 占空比比为0，全为低电平
                                  //WS_Load_frame_up();
}

/*
	 关闭箭头灯条函数
*/
void WS_CloseAll_RECTANGLE(void)
{
    uint16_t i;
    for (i = 0; i < (PIXEL_NUM_REC) * 24; i++)
        send_Buf_rectangle[i] = WS0; // 写入逻辑0的占空比
    for (i = PIXEL_NUM_REC * 24; i < NUM_REC; i++)
        send_Buf_rectangle[i] = 0; // 占空比比为0，全为低电平

    //WS_Load_rectangle();
}
/*
	 关闭边框灯条函数
*/
void WS_CloseAll_FRAME(void)
{
    uint16_t i;
    for (i = 0; i < (PIXEL_NUM_FRAME) * 24; i++)
        send_Buf_frame[i] = WS0; // 写入逻辑0的占空比
    for (i = PIXEL_NUM_FRAME * 24; i < NUM_FRAME; i++)
        send_Buf_frame[i] = 0; // 占空比比为0，全为低电平

    //WS_Load_Frame();
}
/*
	 关闭PCB靶环函数
*/
void WS_CloseAll_Circle(void)
{
    uint16_t i;
    for (i = 0; i < (PIXEL_NUM_CIRCLE) * 24; i++)
        send_Buf_Circle[i] = WS0; // 写入逻辑0的占空比
    for (i = PIXEL_NUM_CIRCLE * 24; i < NUM_CIRCLE; i++)
        send_Buf_Circle[i] = 0; // 占空比比为0，全为低电平
}

///*
//	 关闭PCB靶环函数
//*/
//void WS_CloseAll_Frame(void)
//{
//	uint16_t i;
//	for (i = 0; i < (PIXEL_NUM_FRAME) * 24; i++)
//		send_Buf_frame[i] = WS0; // 写入逻辑0的占空比
//	for (i = PIXEL_NUM_FRAME * 24; i < NUM_FRAME; i++)
//		send_Buf_frame[i] = 0; // 占空比比为0，全为低电平
//
//	//WS_Load_Frame();
//}

/*
	 熄灭矩形灯阵列的两列(8列变6列)
*/
void shutdown_Rect_2_colume(void)
{
    for (uint8_t rate = 0; rate < 7; rate++)
    {
        WS281x_SetPixelColor_RECT(0 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(7 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(8 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(15 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(16 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(23 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(24 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(31 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(32 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(39 + rate * 40, 0, 0, 0);
    }
}
static inline void WS_ResetTail_Generic(uint16_t pixels, uint16_t num, int16_t *buf)
{
    uint32_t start = (uint32_t)pixels * 24u;
    for (uint32_t i = start; i < (uint32_t)num; i++)
        buf[i] = 0;
}
static inline void WS_ResetTail_Frame(void)
{
    WS_ResetTail_Generic(PIXEL_NUM_FRAME, NUM_FRAME, send_Buf_frame);
}

static inline void WS_ResetTail_Rectangle(void)
{
    WS_ResetTail_Generic(PIXEL_NUM_REC, NUM_REC, send_Buf_rectangle);
}

static inline void WS_ResetTail_FrameUp(void)
{
    WS_ResetTail_Generic(PIXEL_NUM_FRAME_UP, NUM_FRAME_UP, send_Buf_frame_up);
}
static inline void WS_ResetTail_Circle(void)
{
    WS_ResetTail_Generic(PIXEL_NUM_CIRCLE, NUM_CIRCLE, send_Buf_Circle);
}

/*
	 点亮边框灯条函数
*/
void WS_WriteAll_RGB_Frame(uint8_t n_R, uint8_t n_G, uint8_t n_B)
{
    uint16_t n = 0;

    for (n = 0; n < PIXEL_NUM_FRAME; n++)
    {
        WS281x_SetPixelRGB_FRAME(n, n_R, n_G, n_B);
    }
    WS_ResetTail_Frame();
    //WS_Load_Frame();
}

/*
	 点亮部分PCB边框函数(待激活休眠状态)
*/
void WS_Write_RGB_Frame_Sleep(uint16_t pixel_num_start, uint16_t pixel_num_end, uint8_t n_R,
                              uint8_t n_G, uint8_t n_B)
{
    uint16_t n = 0;

    for (n = pixel_num_start; n <= pixel_num_end; n++)
    {
        WS281x_SetPixelRGB_FRAME(n, n_R, n_G, n_B);
    }
    WS_ResetTail_Frame();
    //WS_Load_frame();
}
/*
	 点亮PCB上边框函数
*/

void WS_WriteAll_RGB_Frame_up(uint8_t n_R, uint8_t n_G, uint8_t n_B)
{
    uint16_t n = 0;

    for (n = 0; n < PIXEL_NUM_FRAME_UP; n++)
    {
        WS281x_SetPixelRGB_FRAME_UP(n, n_R, n_G, n_B);
    }
    WS_ResetTail_FrameUp();
    //WS_Load_frame_up();
}

/*
	 点亮中间灯带
*/
void WS_WriteAll_RGB_Rect(uint8_t n_R, uint8_t n_G, uint8_t n_B)
{
    uint16_t n = 0;

    for (n = 0; n < PIXEL_NUM_REC; n++)
    {
        WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
    }
    WS_ResetTail_Rectangle();
    //WS_Load_rectangle();
}

/*
	 点亮中间灯带(待激活休眠状态)
*/
void WS_Write_RGB_Rect_Sleep(uint8_t rate, uint8_t n_R, uint8_t n_G, uint8_t n_B)
{
    uint16_t n = 0;

    for (n = 1 + rate * 48; n <= 6 + rate * 48; n++)
    {
        WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
    }
    for (n = 9 + rate * 48; n <= 14 + rate * 48; n++)
    {
        WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
    }
    for (n = 17 + rate * 48; n <= 22 + rate * 48; n++)
    {
        WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
    }
    for (n = 25 + rate * 48; n <= 30 + rate * 48; n++)
    {
        WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
    }
    for (n = 33 + rate * 48; n <= 38 + rate * 48; n++)
    {
        WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
    }
    for (n = 41 + rate * 48; n <= 46 + rate * 48; n++)
    {
        WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
    }
    for (n = 49 + rate * 48; n <= 54 + rate * 48; n++)
    {
        WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
    }

    //WS_Load_rectangle();
}

/*
	 点亮箭头灯带函数
*/
void WS_WriteAll_RGB_REC(uint8_t n_R, uint8_t n_G, uint8_t n_B)
{
    uint16_t bit_24_low, bit_24_mid, bit_24_hig, i, j;
    uint8_t dat[24];
    // 将RGB数据进行转换
    for (bit_24_low = 0; bit_24_low < 8; bit_24_low++)
    {
        dat[bit_24_low] = ((n_G & 0x80) ? WS1 : WS0);
        n_G <<= 1;
    }
    for (bit_24_mid = 0; bit_24_mid < 8; bit_24_mid++)
    {
        dat[bit_24_mid + 8] = ((n_R & 0x80) ? WS1 : WS0);
        n_R <<= 1;
    }
    for (bit_24_hig = 0; bit_24_hig < 8; bit_24_hig++)
    {
        dat[bit_24_hig + 16] = ((n_B & 0x80) ? WS1 : WS0);
        n_B <<= 1;
    }

    for (i = 0; i < PIXEL_NUM_REC; i++)
    {
        for (j = 0; j < 24; j++)
        {
            send_Buf_rectangle[i * 24 + j] = dat[j];
        }
    }

    for (i = PIXEL_NUM_REC * 24; i < NUM_REC; i++)
        send_Buf_rectangle[i] = 0; // 占空比比为0，全为低电平
                                   //WS_Load_rectangle();
}
/*
	 点亮PCB靶环十字函数
*/
void WS_Write_Cross(uint8_t n_R, uint8_t n_G, uint8_t n_B)
{

    WS281x_SetPixelRGB_CIR(0, n_R, n_G, n_B);

    WS281x_SetPixelRGB_CIR(12, n_R, n_G, n_B);

    WS281x_SetPixelRGB_CIR(25, n_R, n_G, n_B);

    WS281x_SetPixelRGB_CIR(38, n_R, n_G, n_B);

    //		WS281x_SetPixelRGB_CIR(50,n_R, n_G, n_B);

    //		WS281x_SetPixelRGB_CIR(61,n_R, n_G, n_B);

    //		WS281x_SetPixelRGB_CIR(72,n_R, n_G, n_B);
    //
    //		WS281x_SetPixelRGB_CIR(84,n_R, n_G, n_B);

    WS281x_SetPixelRGB_CIR(95, n_R, n_G, n_B);

    WS281x_SetPixelRGB_CIR(105, n_R, n_G, n_B);

    WS281x_SetPixelRGB_CIR(115, n_R, n_G, n_B);

    WS281x_SetPixelRGB_CIR(135, n_R, n_G, n_B);

    WS281x_SetPixelRGB_CIR(144, n_R, n_G, n_B);

    WS281x_SetPixelRGB_CIR(152, n_R, n_G, n_B);

    WS281x_SetPixelRGB_CIR(161, n_R, n_G, n_B);

    WS281x_SetPixelRGB_CIR(170, n_R, n_G, n_B);

    WS281x_SetPixelRGB_CIR(178, n_R, n_G, n_B);

    WS281x_SetPixelRGB_CIR(185, n_R, n_G, n_B);

    WS281x_SetPixelRGB_CIR(192, n_R, n_G, n_B);

    WS281x_SetPixelRGB_CIR(225, n_R, n_G, n_B);

    WS281x_SetPixelRGB_CIR(230, n_R, n_G, n_B);

    WS281x_SetPixelRGB_CIR(235, n_R, n_G, n_B);

    WS281x_SetPixelRGB_CIR(240, n_R, n_G, n_B);

    //WS_Load_Circle();
}

/*********************靶环点亮部分***************************/

/*
	 全部点亮
*/
void WS_Write_RGB_ALL_RING(uint8_t n_R, uint8_t n_G, uint8_t n_B)
{
    uint16_t n = 0;
    for (n = 0; n < 272; n++)
    {
        WS281x_SetPixelRGB_CIR(n, n_R, n_G, n_B);
    }

    //WS_Load_Circle();
}
/*
	 十环
*/
void WS_Write_RGB_TEN_RING(uint8_t n_R, uint8_t n_G, uint8_t n_B)
{
    uint16_t n = 0;

    for (n = 268; n < 272; n++)
    {
        WS281x_SetPixelRGB_CIR(n, n_R, n_G, n_B);
    }

    //WS_Load_Circle();
}
/*
	 九环
*/
void WS_Write_RGB_NINE_RING(uint8_t n_R, uint8_t n_G, uint8_t n_B)
{
    uint16_t n = 0;

    for (n = 260; n < 268; n++)
    {
        WS281x_SetPixelRGB_CIR(n, n_R, n_G, n_B);
    }

    //WS_Load_Circle();
}
/*
	 八环
*/
void WS_Write_RGB_EIGHT_RING(uint8_t n_R, uint8_t n_G, uint8_t n_B)
{
    uint16_t n = 0;

    for (n = 245; n < 260; n++)
    {
        WS281x_SetPixelRGB_CIR(n, n_R, n_G, n_B);
    }
    WS_ResetTail_Circle();
    //	WS_Load_Circle();
}
/*
	 七环
*/
void WS_Write_RGB_SEVEN_RING(uint8_t n_R, uint8_t n_G, uint8_t n_B)
{
    uint16_t n = 0;

    for (n = 225; n < 245; n++)
    {
        WS281x_SetPixelRGB_CIR(n, n_R, n_G, n_B);
    }

    //WS_Load_Circle();
}
/*
	 六环
*/
void WS_Write_RGB_SIX_RING(uint8_t n_R, uint8_t n_G, uint8_t n_B)
{
    uint16_t n = 0;

    for (n = 200; n < 225; n++)
    {
        WS281x_SetPixelRGB_CIR(n, n_R, n_G, n_B);
    }

    //WS_Load_Circle();
}
/*
	 五环
*/
void WS_Write_RGB_FIVE_RING(uint8_t n_R, uint8_t n_G, uint8_t n_B)
{
    uint16_t n = 0;

    for (n = 170; n < 200; n++)
    {
        WS281x_SetPixelRGB_CIR(n, n_R, n_G, n_B);
    }

    //WS_Load_Circle();
}
/*
	 四环
*/
void WS_Write_RGB_FOUR_RING(uint8_t n_R, uint8_t n_G, uint8_t n_B)
{
    uint16_t n = 0;

    for (n = 135; n < 170; n++)
    {
        WS281x_SetPixelRGB_CIR(n, n_R, n_G, n_B);
    }

    //WS_Load_Circle();
}
/*
	 三环
*/
void WS_Write_RGB_THREE_RING(uint8_t n_R, uint8_t n_G, uint8_t n_B)
{
    uint16_t n = 0;

    for (n = 95; n < 135; n++)
    {
        WS281x_SetPixelRGB_CIR(n, n_R, n_G, n_B);
    }

    //WS_Load_Circle();
}
/*
	 二环
*/
void WS_Write_RGB_TWO_RING(uint8_t n_R, uint8_t n_G, uint8_t n_B)
{
    uint16_t n = 0;

    for (n = 50; n < 95; n++)
    {
        WS281x_SetPixelRGB_CIR(n, n_R, n_G, n_B);
    }

    //WS_Load_Circle();
}
/*
	 一环
*/
void WS_Write_RGB_ONE_RING(uint8_t n_R, uint8_t n_G, uint8_t n_B)
{
    uint16_t n = 0;

    for (n = 0; n < 50; n++)
    {
        WS281x_SetPixelRGB_CIR(n, n_R, n_G, n_B);
    }

    //WS_Load_Circle();
}

/*
*   数字1
*   figure:数字
*   position:十位0/个位1
*/
uint8_t figure = 0;

void WS_Write_RGB_Figure(uint8_t n_R, uint8_t n_G, uint8_t n_B, uint8_t figure)
{
    uint16_t n = 0;
    uint16_t offset = 64;

    uint8_t tens = figure / 10; // 十位数
    uint8_t ones = figure % 10; // 个位数

    for (n = 64; n < 128 + 64; n++)
    {
        WS281x_SetPixelColor_RECT(n, 0, 0, 0);
    }
    HAL_Delay(10);
    switch (tens)
    {
    case 0:

        for (n = offset + 17; n < offset + 25; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        WS281x_SetPixelColor_RECT(offset + 30, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 33, n_R, n_G, n_B);
        for (n = offset + 39; n < offset + 47; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }

        break;

    case 1:

        WS281x_SetPixelColor_RECT(offset + 18, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 23, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 24, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 30, n_R, n_G, n_B);
        for (n = offset + 33; n < offset + 41; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        WS281x_SetPixelColor_RECT(offset + 55, n_R, n_G, n_B);
        break;

    case 2:
        WS281x_SetPixelColor_RECT(offset + 8, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 9, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 14, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 17, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 21, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 23, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 24, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 27, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 30, n_R, n_G, n_B);
        for (n = offset + 33; n < offset + 36; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        WS281x_SetPixelColor_RECT(offset + 39, n_R, n_G, n_B);
        break;

    case 3:
        WS281x_SetPixelColor_RECT(offset + 17, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 20, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 23, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 24, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 27, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 30, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 33, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 36, n_R, n_G, n_B);
        for (n = offset + 39; n < offset + 47; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }

        break;

    case 4:
        for (n = offset + 17; n < offset + 21; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        WS281x_SetPixelColor_RECT(offset + 27, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 36, n_R, n_G, n_B);
        for (n = offset + 40; n < offset + 47; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        break;

    case 5:
        for (n = offset + 17; n < offset + 21; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        WS281x_SetPixelColor_RECT(offset + 23, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 24, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 27, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 30, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 33, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 36, n_R, n_G, n_B);
        for (n = offset + 39; n < offset + 44; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        WS281x_SetPixelColor_RECT(offset + 46, n_R, n_G, n_B);
        break;

    case 6:
        for (n = offset + 17; n < offset + 25; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        WS281x_SetPixelColor_RECT(offset + 27, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 30, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 33, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 36, n_R, n_G, n_B);
        for (n = offset + 39; n < offset + 44; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        WS281x_SetPixelColor_RECT(offset + 46, n_R, n_G, n_B);

        break;

    case 7:
        WS281x_SetPixelColor_RECT(offset + 17, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 30, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 33, n_R, n_G, n_B);
        for (n = offset + 40; n < offset + 47; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        break;

    case 8:
        for (n = offset + 17; n < offset + 25; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        WS281x_SetPixelColor_RECT(offset + 27, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 30, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 33, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 36, n_R, n_G, n_B);
        for (n = offset + 39; n < offset + 47; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        break;

    case 9:
        for (n = offset + 17; n < offset + 21; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        WS281x_SetPixelColor_RECT(offset + 23, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 24, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 27, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 30, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 33, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 36, n_R, n_G, n_B);
        for (n = offset + 39; n < offset + 47; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }

        break;

    default:

        break;
    }
    offset = 128;
    switch (ones)
    {
    case 0:

        for (n = offset + 17; n < offset + 25; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        WS281x_SetPixelColor_RECT(offset + 30, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 33, n_R, n_G, n_B);
        for (n = offset + 39; n < offset + 47; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }

        break;

    case 1:

        WS281x_SetPixelColor_RECT(offset + 18, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 23, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 24, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 30, n_R, n_G, n_B);
        for (n = offset + 33; n < offset + 41; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        WS281x_SetPixelColor_RECT(offset + 55, n_R, n_G, n_B);
        break;

    case 2:
        WS281x_SetPixelColor_RECT(offset + 8, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 9, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 14, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 17, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 21, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 23, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 24, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 27, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 30, n_R, n_G, n_B);
        for (n = offset + 33; n < offset + 36; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        WS281x_SetPixelColor_RECT(offset + 39, n_R, n_G, n_B);
        break;

    case 3:
        WS281x_SetPixelColor_RECT(offset + 17, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 20, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 23, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 24, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 27, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 30, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 33, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 36, n_R, n_G, n_B);
        for (n = offset + 39; n < offset + 47; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }

        break;

    case 4:
        for (n = offset + 17; n < offset + 21; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        WS281x_SetPixelColor_RECT(offset + 27, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 36, n_R, n_G, n_B);
        for (n = offset + 40; n < offset + 47; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        break;

    case 5:
        for (n = offset + 17; n < offset + 21; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        WS281x_SetPixelColor_RECT(offset + 23, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 24, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 27, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 30, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 33, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 36, n_R, n_G, n_B);
        for (n = offset + 39; n < offset + 44; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        WS281x_SetPixelColor_RECT(offset + 46, n_R, n_G, n_B);
        break;

    case 6:
        for (n = offset + 17; n < offset + 25; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        WS281x_SetPixelColor_RECT(offset + 27, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 30, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 33, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 36, n_R, n_G, n_B);
        for (n = offset + 39; n < offset + 44; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        WS281x_SetPixelColor_RECT(offset + 46, n_R, n_G, n_B);

        break;

    case 7:
        WS281x_SetPixelColor_RECT(offset + 17, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 30, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 33, n_R, n_G, n_B);
        for (n = offset + 40; n < offset + 47; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        break;

    case 8:
        for (n = offset + 17; n < offset + 25; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        WS281x_SetPixelColor_RECT(offset + 27, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 30, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 33, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 36, n_R, n_G, n_B);
        for (n = offset + 39; n < offset + 47; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        break;

    case 9:
        for (n = offset + 17; n < offset + 21; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }
        WS281x_SetPixelColor_RECT(offset + 23, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 24, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 27, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 30, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 33, n_R, n_G, n_B);
        WS281x_SetPixelColor_RECT(offset + 36, n_R, n_G, n_B);
        for (n = offset + 39; n < offset + 47; n++)
        {
            WS281x_SetPixelColor_RECT(n, n_R, n_G, n_B);
        }

        break;

    default:

        break;
    }

    WS_Load_rectangle();
}
/*********************靶环点亮部分***************************/
/* 
	<< 移位运算符：返回绿红蓝顺序的32bit数据,或运算符
	绿红蓝的数据顺序是WS2812通信协议规定的，不是乱设的！
*/
uint32_t WS281x_Color(uint8_t red, uint8_t green, uint8_t blue)
{
    return green << 16 | red << 8 | blue;
}

/**
 * @brief 设置指定灯珠的颜色
 * 
 *  n：第几颗灯珠
 *  i：这颗灯珠24位颜色中的第几位
 *
 *  这一位为1 → 缓冲填WS1
 *  这一位为0 → 缓冲填WS0  (它们是定时器的比较值，用来形成不同长度的高电平
 * 
 * @param n 灯珠编号
 * @param GRBColor 颜色值
 */
void WS281x_SetPixelColor(uint16_t n, uint32_t GRBColor)
{

    uint8_t i;

    for (i = 0; i < 24; ++i)
        send_Buf_Circle[24 * n + i] = (((GRBColor << i) & 0X800000) ? WS1 : WS0);
}

void WS281x_SetPixelColor_RECT(uint16_t n, uint8_t red, uint8_t green, uint8_t blue)
{
    uint8_t i;

    for (i = 0; i < 24; ++i)
    {
        send_Buf_rectangle[24 * n + i] =
            (((WS281x_Color(red, green, blue) << i) & 0X800000) ? WS1 : WS0);
    }
}

/*
	 点亮PCB上边框base函数
*/
void WS281x_SetPixelRGB_FRAME_UP(uint16_t n, uint8_t red, uint8_t green, uint8_t blue)
{
    uint8_t i;

    for (i = 0; i < 24; ++i)
    {
        send_Buf_frame_up[24 * n + i] =
            (((WS281x_Color(red, green, blue) << i) & 0X800000) ? WS1 : WS0);
    }
}
/*
	 点亮灯条边框base函数
*/
void WS281x_SetPixelRGB_FRAME(uint16_t n, uint8_t red, uint8_t green, uint8_t blue)
{
    uint8_t i;

    for (i = 0; i < 24; ++i)
    {
        send_Buf_frame[24 * n + i] =
            (((WS281x_Color(red, green, blue) << i) & 0X800000) ? WS1 : WS0);
    }
}
/*
	 点亮PCB靶环base函数
*/
void WS281x_SetPixelRGB_CIR(uint16_t n, uint8_t red, uint8_t green, uint8_t blue)
{
    uint8_t i;

    for (i = 0; i < 24; ++i)
    {
        send_Buf_Circle[24 * n + i] =
            (((WS281x_Color(red, green, blue) << i) & 0X800000) ? WS1 : WS0);
    }
}

void REC_shape1(uint8_t red, uint8_t green, uint8_t blue)
{
    for (uint8_t rate = 0; rate < 7; rate++)
    {
        //		WS281x_SetPixelColor_RECT(3+rate*40,red,green,blue);
        //		WS281x_SetPixelColor_RECT(4+rate*40,red,green,blue);
        //		WS281x_SetPixelColor_RECT(10+rate*40,red,green,blue);
        //		WS281x_SetPixelColor_RECT(11+rate*40,red,green,blue);
        //		WS281x_SetPixelColor_RECT(12+rate*40,red,green,blue);
        //		WS281x_SetPixelColor_RECT(13+rate*40,red,green,blue);
        //		WS281x_SetPixelColor_RECT(17+rate*40,red,green,blue);
        //		WS281x_SetPixelColor_RECT(18+rate*40,red,green,blue);
        //		WS281x_SetPixelColor_RECT(19+rate*40,red,green,blue);
        //		WS281x_SetPixelColor_RECT(20+rate*40,red,green,blue);
        //		WS281x_SetPixelColor_RECT(21+rate*40,red,green,blue);
        //		WS281x_SetPixelColor_RECT(22+rate*40,red,green,blue);
        //		WS281x_SetPixelColor_RECT(24+rate*40,red,green,blue);
        //		WS281x_SetPixelColor_RECT(25+rate*40,red,green,blue);
        //		WS281x_SetPixelColor_RECT(26+rate*40,red,green,blue);
        //		WS281x_SetPixelColor_RECT(29+rate*40,red,green,blue);
        //		WS281x_SetPixelColor_RECT(30+rate*40,red,green,blue);
        //		WS281x_SetPixelColor_RECT(31+rate*40,red,green,blue);
        //		WS281x_SetPixelColor_RECT(32+rate*40,red,green,blue);
        //		WS281x_SetPixelColor_RECT(33+rate*40,red,green,blue);
        //		WS281x_SetPixelColor_RECT(38+rate*40,red,green,blue);
        //		WS281x_SetPixelColor_RECT(39+rate*40,red,green,blue);

        WS281x_SetPixelColor_RECT(3 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(4 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(10 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(11 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(12 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(13 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(17 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(18 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(19 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(20 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(21 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(22 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(25 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(26 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(29 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(30 + rate * 40, red, green, blue);
    }
}
void REC_shape2(uint8_t red, uint8_t green, uint8_t blue)
{
    for (uint8_t rate = 0; rate < 7; rate++)
    {
        WS281x_SetPixelColor_RECT(0 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(1 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(2 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(3 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(4 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(5 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(6 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(7 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(8 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(9 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(10 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(11 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(12 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(13 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(14 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(15 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(16 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(17 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(18 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(19 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(20 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(21 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(22 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(23 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(24 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(25 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(26 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(27 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(28 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(29 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(30 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(31 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(32 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(33 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(34 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(35 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(36 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(37 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(38 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(39 + rate * 40, 0, 0, 0);
    }
}
void REC_shape3(uint8_t red, uint8_t green, uint8_t blue)
{
    for (uint8_t rate = 0; rate < 7; rate++)
    {
        WS281x_SetPixelColor_RECT(0 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(1 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(2 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(3 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(4 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(5 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(6 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(7 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(8 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(9 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(10 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(11 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(12 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(13 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(14 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(15 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(16 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(17 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(18 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(19 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(20 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(21 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(22 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(23 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(24 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(25 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(26 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(27 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(28 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(29 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(30 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(31 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(32 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(33 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(34 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(35 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(36 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(37 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(38 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(39 + rate * 40, 0, 0, 0);
    }
}
void REC_shape4(uint8_t red, uint8_t green, uint8_t blue)
{
    for (uint8_t rate = 0; rate < 7; rate++)
    {
        WS281x_SetPixelColor_RECT(0 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(1 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(2 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(3 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(4 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(5 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(6 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(7 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(8 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(9 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(10 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(11 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(12 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(13 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(14 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(15 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(16 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(17 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(18 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(19 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(20 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(21 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(22 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(23 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(24 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(25 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(26 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(27 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(28 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(29 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(30 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(31 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(32 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(33 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(34 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(35 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(36 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(37 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(38 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(39 + rate * 40, 0, 0, 0);
    }
}
void REC_shape5(uint8_t red, uint8_t green, uint8_t blue)
{
    for (uint8_t rate = 0; rate < 7; rate++)
    {
        WS281x_SetPixelColor_RECT(0 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(1 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(2 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(3 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(4 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(5 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(6 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(7 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(8 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(9 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(10 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(11 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(12 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(13 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(14 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(15 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(16 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(17 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(18 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(19 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(20 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(21 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(22 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(23 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(24 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(25 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(26 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(27 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(28 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(29 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(30 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(31 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(32 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(33 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(34 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(35 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(36 + rate * 40, 0, 0, 0);
        WS281x_SetPixelColor_RECT(37 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(38 + rate * 40, red, green, blue);
        WS281x_SetPixelColor_RECT(39 + rate * 40, 0, 0, 0);
    }
}
/*
	 点亮箭头函数
*/
uint8_t rec_i;
void LED_rectangle_current(uint8_t red, uint8_t green, uint8_t blue)
{
    if (rec_i == 0)
    {
        REC_shape1(red, green, blue);
    }
    else if (rec_i == 1)
    {
        REC_shape2(red, green, blue);
    }
    else if (rec_i == 2)
    {
        REC_shape3(red, green, blue);
    }
    else if (rec_i == 3)
    {

        REC_shape4(red, green, blue);
    }
    else if (rec_i == 4)
    {

        REC_shape5(red, green, blue);
        rec_i = 0;
    }
    rec_i = (rec_i + 1) % 5;

    shutdown_Rect_2_colume();
}

/*
	 大符状态不可激活灯臂的灯效（1-5组）
*/
void Big_Group_number_Display(uint8_t number, uint8_t n_R, uint8_t n_G, uint8_t n_B)
{
    switch (number)
    {
    case 2:
    {
        WS_Write_RGB_Rect_Sleep(4, n_R, n_G, n_B);
        WS_Write_RGB_Frame_Sleep(31, 53, n_R, n_G, n_B);
    }
    break;
    case 3:
    {
        WS_Write_RGB_Rect_Sleep(3, n_R, n_G, n_B);
        WS_Write_RGB_Rect_Sleep(4, n_R, n_G, n_B);
        WS_Write_RGB_Frame_Sleep(23, 61, n_R, n_G, n_B);
    }
    break;
    case 4:
    {
        WS_Write_RGB_Rect_Sleep(2, n_R, n_G, n_B);
        WS_Write_RGB_Rect_Sleep(3, n_R, n_G, n_B);
        WS_Write_RGB_Rect_Sleep(4, n_R, n_G, n_B);
        WS_Write_RGB_Frame_Sleep(15, 68, n_R, n_G, n_B);
    }
    break;
    case 5:
    {
        WS_Write_RGB_Rect_Sleep(1, n_R, n_G, n_B);
        WS_Write_RGB_Rect_Sleep(2, n_R, n_G, n_B);
        WS_Write_RGB_Rect_Sleep(3, n_R, n_G, n_B);
        WS_Write_RGB_Rect_Sleep(4, n_R, n_G, n_B);
        WS_Write_RGB_Frame_Sleep(8, 78, n_R, n_G, n_B);
    }
    break;
    case 6:
    {
        //				WS_Write_RGB_Rect_Sleep(0, n_R, n_G, n_B);
        //				WS_Write_RGB_Rect_Sleep(1, n_R, n_G, n_B);
        //				WS_Write_RGB_Rect_Sleep(2, n_R, n_G, n_B);
        //				WS_Write_RGB_Rect_Sleep(3, n_R, n_G, n_B);
        //				WS_Write_RGB_Rect_Sleep(4, n_R, n_G, n_B);
        //			  WS_Write_RGB_Frame_Sleep(0,88,n_R, n_G, n_B);
    }
    break;
    default:
        break;
    }

    //shutdown_Rect_2_colume();
}
