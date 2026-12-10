/**
 * @file        can_protocal.c
 * @author      RobotPilots@2020
 * @Version     V1.0
 * @date        9-September-2020
 * @brief       F1与F4之间的CAN业务协议处理。
 * @details     接收时将 F4 报文转交 Board_RX 解析；发送时按本板编号，将Big_Fu_info中的7字节状态反馈打包，通过0x101~0x105上报F4。
 */

/* Includes ------------------------------------------------------------------*/
#include "can_protocal.h"
#include "can.h"
#include "main.h"

Big_Fu_info_t Big_Fu_info[5];
uint8_t can_Dafu_data[8];

/* 初始化五板指令，只有索引 0 默认工作；按原语义不覆盖 Big_group_number。 */
void Board_Order_info_Init(Board_Order_info_t *Order)
{
    unsigned index;
    for (index = 0; index < ENERGY_BOARD_COUNT; ++index)
    {

        Order[index].hitted_so_shutdown = 0;
        Order[index].enable_ready = 0;
        Order[index].Board_Work = (index == 0); //把第 1 片叶片的默认工作标志设为 1
        Order[index].Total_ring_number = 0;
        Order[index].Set_Color = 0;
        Order[index].Small_or_Big = 0;
        Order[index].mode = 0;
    }
}

/* 逐板清除七个反馈字段 */
void Big_Fu_info_Init(Big_Fu_info_t *Big_Fu)
{
    unsigned index;
    for (index = 0; index < ENERGY_BOARD_COUNT; ++index)
    {

        Big_Fu[index].Color = 0;
        Big_Fu[index].Hit_LED_state = 0;
        Big_Fu[index].Last_Color = 0;
        Big_Fu[index].Single_Hit_State = 0;
        Big_Fu[index].Ring_number = 0;
        Big_Fu[index].hit_wrong = 0;
        Big_Fu[index].fb_hitted_so_shutdown = 0;
    }
}

/************** CAN1 信息接收处理 ***************/

void CAN1_rxDataHandler(uint32_t canId, uint8_t *rxBuf)
{
    // 转交传入的缓冲区地址，不在这里替换成固定全局数组。
    Board_RX(canId, rxBuf);
}

/************** CAN1 信息发送处理 ***************/
//main.h里面有声明extern uint8_t board_number这个在config.h的板号编码数组下标
void Board_Info_Tx()
{
    // 本机只上报自身板号
    if (board_number < ENERGY_BOARD_COUNT)
    {
        Energy_EncodeFeedback(can_Dafu_data, &Big_Fu_info[board_number]);
        // F1 的 hcan 句柄绑定 CAN1
        Board_Tx(&hcan, Energy_FeedbackId(board_number), can_Dafu_data, ENERGY_FEEDBACK_SIZE);
    }
}
