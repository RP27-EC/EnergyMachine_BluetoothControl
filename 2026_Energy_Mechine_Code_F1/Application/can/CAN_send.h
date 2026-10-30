/**
 * @file        CAN_send.h
 * @brief       F1板CAN发送数据类型及发送接口声明。
 * @details     定义CAN发送帧类型和F1上报F4的7字节扇叶状态反馈结构体Big_Fu_info_t，声明反馈数组及Board_Tx发送接口。
 */

#ifndef  _CAN_SEND_H
#define  _CAN_SEND_H

#include "main.h"
#include "CAN_receive.h"

typedef struct {
	CAN_TxHeaderTypeDef header;
	uint8_t				data[8];
} CAN_TxFrameTypeDef;

/*发送给F4的数据*/
typedef struct
{   
	  uint8_t  	Color;                 //大符颜色
	  uint8_t  	Last_Color;            //大符颜色
	  uint8_t   Hit_LED_state;         //(击中/未击中)LED状态
	  uint8_t   Single_Hit_State;      //单个扇叶（击中/未击中）状态
	  uint8_t   Ring_number;           //环数
	  uint8_t   hit_wrong;             //打错与否
	  uint8_t   fb_hitted_so_shutdown;  // 击中后关闭的反馈字段
}Big_Fu_info_t;

extern Big_Fu_info_t Big_Fu_info[5];

uint8_t Board_Tx(uint32_t std, uint8_t *data,char can,uint32_t DL);




#endif



