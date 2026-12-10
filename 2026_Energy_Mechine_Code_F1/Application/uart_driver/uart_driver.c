/**
 * @file        uart_driver.c
 * @author      Jackey_Shuo
 * @Version     V1.0
 * @date        9-December-2023
 * @brief       UART Driver Package(Based on HAL).
 */

/* Includes ------------------------------------------------------------------*/
#include "uart_driver.h"
/* External variables --------------------------------------------------------*/
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;
/* Private define -------------------------------------------------------------*/

/* Private function prototypes -----------------------------------------------*/
__WEAK void USART1_rxDataHandler(uint8_t *rxBuf);
__WEAK void USART2_rxDataHandler(uint8_t *rxBuf);
static void uart_rx_idle_callback(UART_HandleTypeDef *huart);

/* Private typedef -----------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
uint8_t usart1_rxbuf[USART1_RX_BUF_LEN];
uint8_t usart2_rxbuf[USART2_RX_BUF_LEN];

/* Exported variables --------------------------------------------------------*/

/* Private functions ---------------------------------------------------------*/

/* Exported functions --------------------------------------------------------*/
/**
  * @brief   callback this function when uart interrupt 
  * @param   uart IRQHandler id
  * @usage   call in uart handler function USARTx_IRQHandler()
  */
void DRV_UART_IRQHandler(UART_HandleTypeDef *huart)
{
    // 判断是否为空闲中断
    if (__HAL_UART_GET_FLAG(huart, UART_FLAG_IDLE) && __HAL_UART_GET_IT_SOURCE(huart, UART_IT_IDLE))
    {
        uart_rx_idle_callback(huart);
    }
    //	if(huart == &huart1)
    //	{
    //		/* clear DMA transfer complete flag */
    //		__HAL_DMA_DISABLE(huart->hdmarx);
    //		if((uint16_t)(usart1_rxbuf[0]<<8|usart1_rxbuf[1])==VISION_SOF)
    //		/* handle dbus data dbus_buf from DMA */
    //		USART1_rxDataHandler(usart1_rxbuf);
    //		memset(usart1_rxbuf, 0, USART1_RX_BUF_LEN);
    //		/* restart dma transmission */
    //		__HAL_DMA_ENABLE(huart->hdmarx);
    //	}
}
/**
  * @brief   clear idle it flag after uart receive a frame data
  * @param   uart IRQHandler id
  * @usage   call in DRV_UART_IRQHandler() function
  */
static void uart_rx_idle_callback(UART_HandleTypeDef *huart)
{
    /* clear idle it flag avoid idle interrupt all the time */
    __HAL_UART_CLEAR_IDLEFLAG(huart);
    if (huart == &huart1)
    {
        /* clear DMA transfer complete flag */
        __HAL_DMA_DISABLE(huart->hdmarx); //暂停 DMA

        for (int i = 0; i < 18; i++) //在数组的前 18 个位置寻找 A5 5A
        {
            if ((uint16_t)(usart1_rxbuf[i] << 8 | usart1_rxbuf[i + 1]) ==
                VISION_SOF) //找到就立即调用解析函数
            {
                USART1_rxDataHandler(&usart1_rxbuf[i]);
            }
        }

        /* handle dbus data dbus_buf from DMA */

        memset(usart1_rxbuf, 0, USART1_RX_BUF_LEN); //清空整个接收数组，恢复 DMA
        /* restart dma transmission */
        __HAL_DMA_ENABLE(huart->hdmarx);
    }
}

void UART_SendData(uint8_t *Data, UART_HandleTypeDef huart)
{
    HAL_UART_Transmit(&huart, Data, sizeof(Data), 5);
}

/**
 *	@brief	USART1 Initialization
 */
void USART1_Init(void)
{
    __HAL_UART_CLEAR_IDLEFLAG(&huart1);
    __HAL_UART_ENABLE_IT(&huart1, UART_IT_IDLE);

    // Enable the DMA transfer for the receiver request
    SET_BIT(huart1.Instance->CR3, USART_CR3_DMAR);

    HAL_DMA_Start_IT(huart1.hdmarx, (uint32_t)&huart1.Instance->DR, (uint32_t)usart1_rxbuf,
                     USART1_RX_BUF_LEN);
}

/**
 *	@brief	USART2 Initialization
 */
void USART2_Init(void)
{
}

/* rxData Handler [Weak] functions -------------------------------------------*/
/**
 *	@brief	[__WEAK] 需要在Potocol Layer中实现具体的 USART2 处理协议
 */
__WEAK void USART2_rxDataHandler(uint8_t *rxBuf)
{
}
/**
 *	@brief	[__WEAK] 需要在Potocol Layer中实现具体的 USART1 处理协议
 */
__WEAK void USART1_rxDataHandler(uint8_t *rxBuf)
{
}
