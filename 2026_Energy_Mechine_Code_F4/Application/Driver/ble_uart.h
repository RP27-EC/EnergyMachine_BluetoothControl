#ifndef F4_BLE_UART_H
#define F4_BLE_UART_H

#include <stdint.h>

void BleUart_Start(void);
void BleUart_Irq(void);
/* Returns 1 for a byte, 0 for empty, -1 for an interrupted byte stream. */
int BleUart_Read(uint8_t *byte);
void BleUart_SendStatus(uint8_t mode, uint8_t direction, int16_t rpm, uint8_t flags);

#endif
