/**
 * @file        uart_protocal.h
 * @author      Jackey_Shuo
 * @Version     V1.0
 * @date        15-July-2024
 * @brief       UART Driver Package(Based on HAL).
 */
#ifndef _UART_PROTOCAL_H__
#define _UART_PROTOCAL_H__
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "uart_driver.h"

//起始字节，协议固定尾0xA5
#define VISION_SOF (0xA55A)

/* 数据长度 */
typedef enum
{
    LEN_RX_PACKET = 18,   //接收包整包长度  一包18字节
    LEN_RX_DATA = 10,     // 接收数据段长度  十个环，每环读数1字节
    LEN_FRAME_HEADER = 6, // 帧头长度6字节
} Rx_Data_Length_t;

//__packed 的作用是让成员紧密排列，避免编译器在成员之间插入填充字节！！！！

/* 帧头格式 */
typedef __packed struct
{
    uint16_t sof;       // 同步头  2字节
    uint8_t frame_type; // 帧类型  1字节
    uint16_t data_length;
    uint8_t pack_type; //包类型
} Frame_Header_t;      //由于使用了_packed，Frame_Header_t的大小为6字节，成员之间没有填充字节

typedef __packed struct
{
    uint8_t ring6; //各环传感器读数
    uint8_t ring7;
    uint8_t ring8;
    uint8_t ring9;
    uint8_t ring10;
    uint8_t ring1;
    uint8_t ring2;
    uint8_t ring3;
    uint8_t ring4;
    uint8_t ring5;
    uint8_t data
        [LEN_RX_PACKET]; //额外保存原始接收数据  数组长度18 都是uint8_t 所以这个数组的大小就是18字节
} Rx_Data_t;             //共28字节

/* 接收包格式 */
typedef __packed struct
{
    Frame_Header_t FrameHeader; // 帧头
    Rx_Data_t RxData;           // 数据
} Rx_Packet_t;                  //共28+6=34字节

extern Rx_Packet_t Rx_Packet;
void Uart_Data_Update(Rx_Packet_t *Target_Pack, uint8_t *rxBuf);
#endif
