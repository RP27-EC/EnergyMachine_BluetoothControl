/**
 * @file        uart_driver.h
 * @author      Jackey_Shuo
 * @Version     V1.0
 * @date        9-December-2023
 * @brief       UART Driver Package(Based on HAL).
 */

#ifndef _UART_DRIVER_H_
#define _UART_DRIVER_H_

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"
#include "string.h"
#include "uart_protocal.h"
#define USART1_RX_BUF_LEN 54
#define USART2_RX_BUF_LEN 350
/*
*	 ¿ÕÏÐÖÐ¶Ïº¯Êý
*/
void DRV_UART_IRQHandler(UART_HandleTypeDef *huart);
void UART_SendData(uint8_t *Data, UART_HandleTypeDef huart);
void USART1_Init(void);
void USART2_Init(void);

#endif
