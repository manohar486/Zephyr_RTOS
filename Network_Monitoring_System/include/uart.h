#ifndef UART_H
#define UART_H

#include <stdint.h>
#include <stddef.h>
#include <stm32f4xx.h>

typedef struct uart {
    USART_TypeDef *uart;
    GPIO_TypeDef *tx_port;
    GPIO_TypeDef *rx_port;
    uint8_t tx_pin;
    uint8_t rx_pin;
    uint8_t tx_af;
    uint8_t rx_af;
    uint32_t baudrate;
} uart_config_t;

/* manu_f401 board clock tree: HSI 16 MHz, APB1=/1, APB2=/1. */
#define UART_PCLK1_FREQ 16000000U
#define UART_PCLK2_FREQ 16000000U
#define UART_PCLK_FREQ  UART_PCLK2_FREQ

typedef struct {
    uint32_t hardware_overrun;
    uint32_t framing_errors;
    uint32_t noise_errors;
    uint32_t parity_errors;
    uint32_t ring_drops;
} uart_rx_stats_t;

int uart_init(const uart_config_t *config);

int uart_transmit(USART_TypeDef *uart,
                  const uint8_t *data,
                  size_t len);

/* Non-blocking read from the USART6 interrupt-driven RX ring. */
int uart_rx_read(USART_TypeDef *uart, uint8_t *data, size_t max_len);
void uart_rx_flush(USART_TypeDef *uart);
void uart_rx_get_stats(uart_rx_stats_t *stats);

int uart_receive(USART_TypeDef *uart,
                 uint8_t *data,
                 size_t len,
                 uint32_t timeout_ms);

#endif /* UART_H */
