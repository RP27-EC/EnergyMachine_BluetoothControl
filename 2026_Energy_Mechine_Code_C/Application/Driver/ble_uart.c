#include "ble_uart.h"
#include "../../../Common/power_rune_ble.h"
#include "usart.h"

enum
{
    RX_CAPACITY = 128,
    RX_MASK = RX_CAPACITY - 1
};

static volatile uint8_t rx_ring[RX_CAPACITY];
static volatile uint8_t rx_head;
static volatile uint8_t rx_tail;
static volatile uint8_t rx_gap;

static uint8_t tx_frame[RUNE_STATUS_SIZE];
static volatile uint8_t tx_pos = RUNE_STATUS_SIZE;

void BleUart_Start(void)
{
    __HAL_UART_CLEAR_OREFLAG(&huart1);
    SET_BIT(USART1->CR3, USART_CR3_EIE);
    SET_BIT(USART1->CR1, USART_CR1_RXNEIE);
}

void BleUart_Irq(void)
{
    uint32_t status = USART1->SR;
    const uint32_t errors = USART_SR_ORE | USART_SR_FE | USART_SR_NE | USART_SR_PE;
    if (status & (USART_SR_RXNE | errors))
    {
        /* The SR read followed by DR clears RXNE and the receive error flags. */
        uint8_t byte = (uint8_t)USART1->DR;
        uint8_t next = (rx_head + 1u) & RX_MASK;
        if ((status & errors) || next == rx_tail)
            rx_gap = 1;
        else if (!rx_gap)
        {
            rx_ring[rx_head] = byte;
            rx_head = next;
        }
    }

    if ((status & USART_SR_TXE) && (USART1->CR1 & USART_CR1_TXEIE))
    {
        USART1->DR = tx_frame[tx_pos++];
        if (tx_pos == RUNE_STATUS_SIZE)
            CLEAR_BIT(USART1->CR1, USART_CR1_TXEIE);
    }
}

int BleUart_Read(uint8_t *byte)
{
    if (rx_gap)
    {
        uint32_t primask = __get_PRIMASK();
        __disable_irq();
        rx_tail = rx_head;
        rx_gap = 0;
        __set_PRIMASK(primask);
        return -1;
    }
    if (rx_head == rx_tail)
        return 0;

    *byte = rx_ring[rx_tail];
    rx_tail = (rx_tail + 1u) & RX_MASK;
    return 1;
}

void BleUart_SendStatus(uint8_t mode, uint8_t direction, int16_t rpm, uint8_t flags)
{
    if (tx_pos != RUNE_STATUS_SIZE)
        return;

    Rune_EncodeStatus(tx_frame, mode, direction, rpm, flags);
    tx_pos = 0;
    __DMB();
    SET_BIT(USART1->CR1, USART_CR1_TXEIE);
}
