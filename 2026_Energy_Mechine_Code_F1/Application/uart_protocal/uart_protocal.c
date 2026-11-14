/**
 * @file        uart_protocal.h
 * @author      Jackey_Shuo
 * @Version     V1.0
 * @date        15-July-2024
 * @brief       UART Driver Package(Based on HAL).
 */
/* Includes ------------------------------------------------------------------*/
#include "uart_protocal.h"
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;

Rx_Packet_t Rx_Packet;

/**
 *	@brief	串口数据解析协议
 */
void Uart_Data_Update(Rx_Packet_t *Target_Pack, uint8_t *rxBuf)
{
    if ((uint16_t)(rxBuf[0] << 8 | rxBuf[1]) == VISION_SOF)
    {
        memcpy(Target_Pack->RxData.data, rxBuf, LEN_RX_PACKET);
        memcpy(Target_Pack, Target_Pack->RxData.data, 16);
    }
}
/*
*	@brief	在串口1中解析数据
*/
void USART1_rxDataHandler(uint8_t *rxBuf)
{

    //UART_SendData(rxBuf,huart1);
    Uart_Data_Update(&Rx_Packet, rxBuf);
}

/*
*	@brief	在串口2中解析数据
*/
void USART2_rxDataHandler(uint8_t *rxBuf)
{

    //UART_SendData(rxBuf,huart1);

    Uart_Data_Update(&Rx_Packet, rxBuf);
}
