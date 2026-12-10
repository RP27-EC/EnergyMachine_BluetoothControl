/**
 * @file        can_potocal.c
 * @author      RobotPilots@2022
 * @Version     V1.0
 * @date        2022
 * @brief       CAN Potocal.
 */

/* Includes ------------------------------------------------------------------*/
#include "can_protocal.h"
#include "main.h"
#include "string.h"
uint8_t Can_Board_Order_data[8];
extern Board_Order_info_t Board_Order_info[5];
static uint8_t last_ring_mode = 0xFF;
/*************** 信息接收处理 ***************/
/**
 *	@brief	CAN1 接收数据 数据处理
 */

void CAN1_rxDataHandler(uint32_t canId, uint8_t *rxBuf)
{
    BOARD_CAN1_RX(canId, rxBuf);
}
/**
 *	@brief	CAN2 接收数据
 */
void CAN2_rxDataHandler(uint32_t canId, uint8_t *rxBuf)
{

    MOTOR_CAN2_RX(canId, rxBuf);
}
/************** 信息发送处理 ***************/
/**
 *	@brief	CAN1 发送数据 数据处理
 */
uint16_t i = 0;
void Board_Info_Tx(void)
{

    i++;
    // 保留先自增再取模：首次发索引 1，达到 30000 后再按原规则清零。
    unsigned index = i % ENERGY_BOARD_COUNT;
    Energy_EncodeOrder(Can_Board_Order_data, &Board_Order_info[index]);
    Board_Tx(&hcan1, Energy_OrderId(index), Can_Board_Order_data, ENERGY_ORDER_SIZE);

    if (i >= 30000)
    {
        i = 0;
    }
}

//F4发送环模式，存在data[0]，其他位为0，发送长度为8字节，注意此处单独一条报文里面只有data0有值是环模式
void Ring_mode_Tx(uint8_t ring_mode)
{
    if (ring_mode == last_ring_mode)
        return;
    last_ring_mode = ring_mode;
    uint8_t data[8] = {0};
    data[ENERGY_RING_MODE_OFFSET] = ring_mode;
    Board_Tx(&hcan1, ENERGY_RING_MODE_ID, data, sizeof(data));
}
