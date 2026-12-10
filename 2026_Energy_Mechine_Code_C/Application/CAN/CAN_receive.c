/**
  ****************************(C) COPYRIGHT 2022 DJI****************************
  * @file       can_receive.c/h
  * @brief      there is CAN interrupt function  to receive motor data,
  *             and CAN send function to send motor current to control motor.
  *             这里是CAN中断接收函数，接收电机数据,CAN发送函数发送电机电流控制电机.
  * @note       
  * @history
  *  Version    Date            Author          Modification
  *  V1.0.0          RM              1. done
  *
  @verbatim
  ==============================================================================

  ==============================================================================
  @endverbatim
  ****************************(C) COPYRIGHT 2022 DJI****************************
  */

#include "CAN_receive.h"
#include "can_protocal.h"
#include "main.h"

extern CAN_HandleTypeDef hcan1;
extern CAN_HandleTypeDef hcan2;

uint8_t can1_rx_data[8];
uint8_t can2_rx_data[8];
CAN_RxHeaderTypeDef hcan1RxFrame;
CAN_RxHeaderTypeDef hcan2RxFrame;

CAN_TxFrameTypeDef hcan1TxFrame;
CAN_TxFrameTypeDef hcan2TxFrame;

Board_Order_info_t Board_Order_info[5];
Big_Fu_info_t Big_Fu_info[5];

void BOARD_CAN1_RX(uint32_t canId, uint8_t *rxBuf)
{
    switch (canId)
    {
    case ENERGY_FEEDBACK_ID_1:
    {
        // 使用本帧传入的数据地址；当前 HAL 路径仍指向原全局数组，无额外拷贝。
        Energy_DecodeFeedback(&Big_Fu_info[0], rxBuf);
        break;
    }
    case ENERGY_FEEDBACK_ID_2:
    {
        Energy_DecodeFeedback(&Big_Fu_info[1], rxBuf);
        break;
    }
    case ENERGY_FEEDBACK_ID_3:
    {
        Energy_DecodeFeedback(&Big_Fu_info[2], rxBuf);
        break;
    }
    case ENERGY_FEEDBACK_ID_4:
    {
        Energy_DecodeFeedback(&Big_Fu_info[3], rxBuf);
        break;
    }
    case ENERGY_FEEDBACK_ID_5:
    {
        Energy_DecodeFeedback(&Big_Fu_info[4], rxBuf);

        break;
    }

    default:
    {
        break;
    }
    }
}

/* FIFO0 收到报文后按总线分发。CAN1 接收叶片反馈，CAN2 接收电机反馈。 */
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
    if (hcan->Instance == CAN1)
    {
        HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &hcan1RxFrame, can1_rx_data);

        CAN1_rxDataHandler(hcan1RxFrame.StdId, can1_rx_data);
    }
    else if (hcan->Instance == CAN2)
    {
        HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &hcan2RxFrame, can2_rx_data);

        CAN2_rxDataHandler(hcan2RxFrame.StdId, can2_rx_data);
    }
}

/* Private functions ---------------------------------------------------------*/
/* bxCAN shares these filter banks across the two buses. */
enum { CAN2_FILTER_START_BANK = 14 };

/**
 *	@brief	CAN 标识符过滤器复位成默认配置
 */
static void CAN_Filter_ParamsInit(CAN_FilterTypeDef *sFilterConfig, uint32_t bank)
{
    sFilterConfig->FilterIdHigh = 0;
    sFilterConfig->FilterIdLow = 0;
    sFilterConfig->FilterMaskIdHigh = 0;                    // 不过滤
    sFilterConfig->FilterMaskIdLow = 0;                     // 不过滤
    sFilterConfig->FilterFIFOAssignment = CAN_FILTER_FIFO0; // 过滤器关联到FIFO0
    sFilterConfig->FilterBank = bank;
    sFilterConfig->FilterMode = CAN_FILTERMODE_IDMASK;      // 标识符屏蔽模式
    sFilterConfig->FilterScale = CAN_FILTERSCALE_32BIT;     // 32位宽
    sFilterConfig->FilterActivation = ENABLE;               // 激活滤波器
    sFilterConfig->SlaveStartFilterBank = CAN2_FILTER_START_BANK;
}

/* Exported functions --------------------------------------------------------*/
/**
 *	@brief	CAN1 初始化
 */
void CAN1_Init(void)
{
    CAN_FilterTypeDef sFilterConfig;

    // 配置CAN标识符滤波器
    CAN_Filter_ParamsInit(&sFilterConfig, 0);
    HAL_CAN_ConfigFilter(&hcan1, &sFilterConfig);
    // 使能接收中断
    HAL_CAN_ActivateNotification(&hcan1, CAN_IT_RX_FIFO0_MSG_PENDING);

    // 开启CAN1
    HAL_CAN_Start(&hcan1);
}

/**
 *	@brief	CAN2 初始化
 */
void CAN2_Init(void)
{
    CAN_FilterTypeDef sFilterConfig;

    // 配置CAN标识符滤波器
    CAN_Filter_ParamsInit(&sFilterConfig, CAN2_FILTER_START_BANK);
    HAL_CAN_ConfigFilter(&hcan2, &sFilterConfig);

    // 使能接收中断
    HAL_CAN_ActivateNotification(&hcan2, CAN_IT_RX_FIFO0_MSG_PENDING);

    // 开启CAN2
    HAL_CAN_Start(&hcan2);
}
