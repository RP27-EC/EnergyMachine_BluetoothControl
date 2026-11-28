/**
 * @file        CAN_receive.c
 * @copyright   (C) COPYRIGHT 2022 DJI
 * @brief       F1板CAN接收初始化及F4控制指令解析。
 * @details     配置过滤器、开启FIFO0接收通知并启动CAN；通过接收回调读取报文，将0x301~0x305控制指令存入对应的Board_Order_info，将0x306数据存入ring_mode。
 */

#include "CAN_receive.h"
#include "can_protocal.h"
#include "main.h"

extern CAN_HandleTypeDef hcan;

uint8_t can1_rx_data[8];
uint8_t ring_mode = 0;
uint8_t can_online = 0; // 收到过一次F4的CAN帧即置1
CAN_RxHeaderTypeDef hcan1RxFrame;

Board_Order_info_t Board_Order_info[5];

//上述将.h文件中定义的结构体变量实例化，方便在.c文件中使用

/* Private functions ---------------------------------------------------------*/
/**
 *	@brief	CAN 标识符过滤器复位成默认配置
 */
static void CAN_Filter_ParamsInit(CAN_FilterTypeDef *sFilterConfig)
{
    sFilterConfig->FilterIdHigh = 0;
    sFilterConfig->FilterIdLow = 0;
    sFilterConfig->FilterMaskIdHigh = 0;                    // 不过滤
    sFilterConfig->FilterMaskIdLow = 0;                     // 不过滤
    sFilterConfig->FilterFIFOAssignment = CAN_FILTER_FIFO0; // 过滤器关联到FIFO0
    sFilterConfig->FilterBank = 0;                          // 设置过滤器0
    sFilterConfig->FilterMode = CAN_FILTERMODE_IDMASK;      // 标识符屏蔽模式
    sFilterConfig->FilterScale = CAN_FILTERSCALE_32BIT;     // 32位宽
    sFilterConfig->FilterActivation = ENABLE;               // 激活滤波器
    sFilterConfig->SlaveStartFilterBank = 0;
}

/* Exported functions --------------------------------------------------------*/
/**
 *	@brief	CAN1 初始化
 */
void CAN1_Init(void)
{
    CAN_FilterTypeDef sFilterConfig;

    // 配置CAN标识符滤波器
    CAN_Filter_ParamsInit(&sFilterConfig);
    HAL_CAN_ConfigFilter(&hcan, &sFilterConfig);

    // 使能接收中断
    HAL_CAN_ActivateNotification(&hcan, CAN_IT_RX_FIFO0_MSG_PENDING);

    // 开启CAN1
    HAL_CAN_Start(&hcan);
}

/**
 *	@brief	CAN 接收中断回调函数
 */

/**
  * @brief          HAL CAN FIFO0 callback for F4 messages
  * @param[in]      hcan, the point to CAN handle
  * @retval         none
  */
/**
  * @brief          HAL 的 CAN FIFO0 回调，接收 F4 报文。
  * @param[in]      hcan:CAN句柄指针
  * @retval         none
  */
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
    if (hcan->Instance == CAN1)
    {
        HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &hcan1RxFrame, can1_rx_data);

        CAN1_rxDataHandler(hcan1RxFrame.StdId, can1_rx_data);
    }
}

/*每篇扇叶的信息
因为这些成员都是 uint8_t，接收数组 can1_rx_data 的元素也都是 uint8_t*/
void Board_RX(uint32_t ID, uint8_t *data)
{
    can_online = 1; // 收到 CAN 报文后允许坏环统计开始。

    switch (ID)
    {

    case ENERGY_ORDER_ID_1: //0x301
    {
        // 使用本帧传入的数据地址；当前 HAL 路径仍指向原全局数组，无额外拷贝。
        Energy_DecodeOrder(&Board_Order_info[0], data); //第一篇扇叶
        break;
    }

    case ENERGY_ORDER_ID_2: //0x302
    {
        Energy_DecodeOrder(&Board_Order_info[1], data);
        break;
    }

    case ENERGY_ORDER_ID_3:
    {
        Energy_DecodeOrder(&Board_Order_info[2], data);
        break;
    }

    case ENERGY_ORDER_ID_4:
    {
        Energy_DecodeOrder(&Board_Order_info[3], data);
        break;
    }

    case ENERGY_ORDER_ID_5:
    {
        Energy_DecodeOrder(&Board_Order_info[4], data);
        break;
    }

    case ENERGY_RING_MODE_ID:
    {
        ring_mode = data[ENERGY_RING_MODE_OFFSET];
        //里的传进去的data数组也是can1_rx_data[0]，这是由HAL库函数和自定义函数嵌套导致的结果
        //但这种写法不统一，不像上面的分支一样接口更加清晰明显
        break;
    }

    default:
    {
        break;
    }
    }
}
