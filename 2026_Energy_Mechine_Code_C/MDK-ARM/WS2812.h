#ifndef _WS2812_H
#define _WS2812_H


#include "main.h"

#define PIXEL_NUM_R  64
#define NUM_R (24*PIXEL_NUM_R + 224)        // Reset 280us / 1.25us = 224

#define WS1  70
#define WS0  35


void WS_Write_R(uint8_t n_R, uint8_t n_G, uint8_t n_B );
void WS_ClearFrameRange(int16_t *buffer, uint16_t pixel_start, uint16_t pixel_num);
void WS_ShowNum_TimeRing(uint8_t time, uint8_t ring, uint8_t n_R, uint8_t n_G, uint8_t n_B);

#define PIXEL_NUM_RING  72
#define NUM_RING (24*PIXEL_NUM_RING + 224)        // Reset 280us / 1.25us = 224
extern int16_t send_Buf_Ring[NUM_RING];

#endif
