#ifndef __UART_DRV_H
#define __UART_DRV_H

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

void DRV_UART_IRQHandler(UART_HandleTypeDef *huart);

void UART_SendData(uint8_t *Data, UART_HandleTypeDef huart);

void USART3_Init(void);
void USART3_Init(void);
void USART5_Init(void);
#endif
