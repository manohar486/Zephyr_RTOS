#ifndef UART_H
#define UART_H

#include <stdint.h>
#include <stddef.h>
#include <stm32f4xx.h>

typedef struct uart
{
    USART_TypeDef *uart;

    GPIO_TypeDef *tx_port;
    GPIO_TypeDef *rx_port;

    uint8_t tx_pin;
    uint8_t rx_pin;

    uint8_t tx_af;
    uint8_t rx_af;

    uint32_t baudrate;

} uart_config_t;

#define UART_PCLK_FREQ 16000000U

int uart_init(const uart_config_t *config);

int uart_transmit(USART_TypeDef *uart,
                  const uint8_t *data,
                  size_t len);

int uart_receive(USART_TypeDef *uart,
                 uint8_t *data,
                 size_t len,
                 uint32_t timeout_ms);

#endif /* UART_H */
