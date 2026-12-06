#include "WS2812.h"

extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim8;

int16_t send_Buf_R[NUM_R] ;
int16_t send_Buf_Ring[NUM_RING];

static volatile uint8_t ws_busy = 0;
static volatile uint8_t ws_timering_busy = 0;

/*按照数码管，start表示对应数码管abcdefg的起始位置，len表示长度，mask表示亮的位即换为二进制*/
static const uint8_t ws_seg_start[7] = {3, 5, 15, 13, 10, 0, 8};
static const uint8_t ws_seg_len[7] = {2, 3, 3, 2, 3, 3, 2};
static const uint8_t ws_digit_mask[10] =
{
    0x3F,
    0x06,
    0x5B,
    0x4F,
    0x66,
    0x6D,
    0x7D,
    0x07,
    0x7F,
    0x6F
};

// 由于每次传输都只传哪些是需要亮的，原来多的亮的没法去掉，
// 需要这个来把原来亮的去掉，清除指定像素范围的帧数据并在末尾写入复位时序填充
void WS_ClearFrameRange(int16_t *buffer, uint16_t pixel_start, uint16_t pixel_num)
{
	uint16_t i;

	for (i = pixel_start * 24; i < (pixel_start + pixel_num) * 24; i++)
		buffer[i] = WS0;

	// 将复位时序填充写到该缓冲区的末尾（最后 224 个半字），避免覆盖缓冲区中其它像素数据
	uint32_t total_pixels = 0;
	if (buffer == send_Buf_R)
		total_pixels = PIXEL_NUM_R;
	else if (buffer == send_Buf_Ring)
		total_pixels = PIXEL_NUM_RING;
	else
		total_pixels = (uint32_t)(pixel_start + pixel_num);

	for (i = total_pixels * 24; i < total_pixels * 24 + 224; i++)
		buffer[i] = 0;
}

// 将单个像素的 GRB 值编码为 24 个 PWM 比较值并写入缓冲区
static void WS_EncodePixel(int16_t *buffer, uint16_t pixel_index, uint8_t n_R, uint8_t n_G, uint8_t n_B)
{
	uint16_t base;
	uint8_t dat[24];
	uint8_t bit_24_low;
	uint8_t bit_24_mid;
	uint8_t bit_24_hig;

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

	base = pixel_index * 24;
	for (bit_24_low = 0; bit_24_low < 24; bit_24_low++)
		buffer[base + bit_24_low] = dat[bit_24_low];
}

// 点亮 7 段数码管中的指定段，
// ws_seg_start[段号] = 这一段从第几号灯珠开始亮 ws_seg_len[段号] = 这一段一共亮几颗灯珠
// digit_pos: 0/1 表示两个 18-pixel 分组中的哪一组；segment：0-6 对应 a-g 
static void WS_SetSegment(int16_t *buffer, uint8_t digit_pos, uint8_t segment, uint8_t n_R, uint8_t n_G, uint8_t n_B)
{
	uint8_t i;
	uint8_t base_index;

	if (segment >= 7)
		return;

	base_index = (uint8_t)(digit_pos * 18);
	for (i = 0; i < ws_seg_len[segment]; i++)
		WS_EncodePixel(buffer,
			base_index + ws_seg_start[segment] + i, 
			n_R, n_G, n_B);
}

// 在给定位置绘制单个十进制数字（7 段），使用指定颜色
static void WS_ShowDigitAt(int16_t *buffer, uint16_t pixel_num, uint8_t digit_pos, uint8_t digit, uint8_t n_R, uint8_t n_G, uint8_t n_B)
{
	uint8_t segment;
	uint8_t mask;
	// 安全判断：数字超过9 或 位置越界 → 直接退出
	if (digit > 9 || digit_pos >= (pixel_num / 18))
		return;
	// 取出这个数字对应的 7 段亮灯掩码
	mask = ws_digit_mask[digit];
	// 遍历 7 段，逐段判断要不要亮
	for (segment = 0; segment < 7; segment++)
	{
		if (mask & (1 << segment))// 判断要不要亮
			WS_SetSegment(buffer, digit_pos, segment, n_R, n_G, n_B);
	}
}

// 在Time或者Ring两个地方存储两位数字信息并引到一位数字上去
static void WS_ShowNumberTwoDigitsAt(int16_t *buffer, uint16_t pixel_num, uint16_t digit_pos_start, uint8_t num, uint8_t n_R, uint8_t n_G, uint8_t n_B)
{
	uint8_t tens;
	uint8_t ones;

	WS_ClearFrameRange(buffer, digit_pos_start * 18, 36);

	if (num > 99)
		return;

	ones = (uint8_t)(num % 10);
	tens = (uint8_t)(num / 10);

	WS_ShowDigitAt(buffer, pixel_num, (uint8_t)(digit_pos_start + 1), ones, n_R, n_G, n_B);
	WS_ShowDigitAt(buffer, pixel_num, (uint8_t)digit_pos_start, tens, n_R, n_G, n_B);
}

// 使用 TIM1 通道 1 和 DMA 发送 send_Buf_R 的缓冲区到 PWM（用于大字 R 区）
static void WS_Load_R(void)
{
    if(ws_busy) return;
    ws_busy = 1;
    HAL_TIM_PWM_Start_DMA(&htim1, TIM_CHANNEL_1, (uint32_t*)send_Buf_R, NUM_R);
}

// 关闭整个大字 R 区（写入全零并触发发送）
void WS_CloseAll_R(void)
{
	WS_ClearFrameRange(send_Buf_R, 0, PIXEL_NUM_R);
	WS_Load_R();
}

// TIM8 channel 1 drives the score and time display on C-board PWM5.
static void WS_Load_Ring(void)
{
	if (ws_timering_busy)
		return;

	ws_timering_busy = 1;
	HAL_TIM_PWM_Start_DMA(&htim8, TIM_CHANNEL_1, (uint32_t*)send_Buf_Ring, NUM_RING);
}

// PWM 传输完成回调：检测到好了就换下一轮传输
void HAL_TIM_PWM_PulseFinishedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM1 && htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1)
    {
        HAL_TIM_PWM_Stop_DMA(&htim1, TIM_CHANNEL_1);
        __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
        ws_busy = 0;
    }

    if (htim->Instance == TIM8 && htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1)
    {
        HAL_TIM_PWM_Stop_DMA(&htim8, TIM_CHANNEL_1);
        __HAL_TIM_SET_COMPARE(&htim8, TIM_CHANNEL_1, 0);
        ws_timering_busy = 0;
    }
}

/*
	 大符中心R字体
*/
	// 将指定颜色写入整个大字 R 区并发送
	void WS_Write_R(uint8_t n_R, uint8_t n_G, uint8_t n_B )
{
	uint16_t i;

	for (i = 0; i < PIXEL_NUM_R; i++)
		WS_EncodePixel(send_Buf_R, i, n_R, n_G, n_B);

	for (i = PIXEL_NUM_R * 24; i < NUM_R; i++)
		send_Buf_R[i] = 0; // 占空比比为0，全为低电平
	
	WS_Load_R();
}


// 使用时调用这个就好了，左边时间右边环数
void WS_ShowNum_TimeRing(uint8_t time, uint8_t ring, uint8_t n_R, uint8_t n_G, uint8_t n_B)
{
	
	WS_ShowNumberTwoDigitsAt(send_Buf_Ring, PIXEL_NUM_RING, 0, time, n_R, n_G, n_B);
	WS_ShowNumberTwoDigitsAt(send_Buf_Ring, PIXEL_NUM_RING, 2, ring, n_R, n_G, n_B);
	WS_Load_Ring();
}
