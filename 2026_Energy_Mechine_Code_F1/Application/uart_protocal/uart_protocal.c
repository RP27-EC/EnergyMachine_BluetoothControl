/**
 * @file        uart_protocal.c
 * @author      Jackey_Shuo
 * @Version     V1.0
 * @date        15-July-2024
 * @brief       UART Driver Package(Based on HAL).
 */
/* Includes ------------------------------------------------------------------*/
#include "uart_protocal.h"

RingReadings_t ring_readings;

/* 检查帧起始标记，再按串口报文中的字节顺序更新十环读数。 */
static void Uart_Data_Update(const uint8_t *rxBuf)
{
    uint16_t frame_start = (uint16_t)((rxBuf[0] << 8) | rxBuf[1]);
    if (frame_start != VISION_SOF)
        return;

    // 跳过 6 字节帧头，数据区先放 6～10 环，再放 1～5 环。
    const uint8_t *ring_bytes = rxBuf + LEN_FRAME_HEADER;

    ring_readings.ring6 = ring_bytes[0];
    ring_readings.ring7 = ring_bytes[1];
    ring_readings.ring8 = ring_bytes[2];
    ring_readings.ring9 = ring_bytes[3];
    ring_readings.ring10 = ring_bytes[4];
    ring_readings.ring1 = ring_bytes[5];
    ring_readings.ring2 = ring_bytes[6];
    ring_readings.ring3 = ring_bytes[7];
    ring_readings.ring4 = ring_bytes[8];
    ring_readings.ring5 = ring_bytes[9];
}

/*
*	@brief	在串口1中解析数据
*/
void USART1_rxDataHandler(uint8_t *rxBuf)
{

    //UART_SendData(rxBuf,huart1);
    Uart_Data_Update(rxBuf);
}

/*
*	@brief	在串口2中解析数据
*/
void USART2_rxDataHandler(uint8_t *rxBuf)
{

    //UART_SendData(rxBuf,huart1);

    Uart_Data_Update(rxBuf);
}
