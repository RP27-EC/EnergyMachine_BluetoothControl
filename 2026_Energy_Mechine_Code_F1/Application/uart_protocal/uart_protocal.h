/**
 * @file        uart_protocal.h
 * @author      Jackey_Shuo
 * @Version     V1.0
 * @date        15-July-2024
 * @brief       UART Driver Package(Based on HAL).
 */
#ifndef _UART_PROTOCAL_H__
#define _UART_PROTOCAL_H__
#include <stdint.h>

/* 传感器串口报文共 18 字节，下面是从 0 开始的字节下标：
 * 0～5 为帧头：起始标记 A5 5A、帧类型（1 字节）、数据长度（2 字节）、包类型（1 字节）。
 * 6～15 为十环读数：先 6～10 环，再 1～5 环，每环 1 字节。
 * 16～17 为末尾两个字节，十环解析不读取它们。
 */
#define VISION_SOF (0xA55A) //起始标记
#define LEN_FRAME_HEADER 6u //帧头长度

/* F1 内部保存的十环读数，成员按环号排列。线上字节顺序由解析函数处理。 */
typedef struct
{
    uint8_t ring1;
    uint8_t ring2;
    uint8_t ring3;
    uint8_t ring4;
    uint8_t ring5;
    uint8_t ring6;
    uint8_t ring7;
    uint8_t ring8;
    uint8_t ring9;
    uint8_t ring10;
} RingReadings_t;

extern RingReadings_t ring_readings;

/* rxBuf 指向报文开头，调用方需提供帧头等，具体看实现函数即可知道。 */
void Uart_Data_Update(const uint8_t *rxBuf);
void USART1_rxDataHandler(uint8_t *rxBuf);
void USART2_rxDataHandler(uint8_t *rxBuf);
#endif
