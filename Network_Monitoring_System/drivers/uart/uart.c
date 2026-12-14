#include <stm32f4xx.h>
#include <zephyr/kernel.h>
#include <zephyr/irq.h>

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "uart.h"
#include "gpio.h"

/*
 * USART6 has one RX producer (the IRQ handler) and one consumer
 * (Wi-Fi setup or the TCP server). Consumers are serialized by the
 * TCP server mutex after server startup.
 */
#define UART6_RX_RING_SIZE 2048U
#define UART6_RX_RING_MASK (UART6_RX_RING_SIZE - 1U)

#if (UART6_RX_RING_SIZE & UART6_RX_RING_MASK) != 0
#error "UART6_RX_RING_SIZE must be a power of two"
#endif

static uint8_t uart6_rx_ring[UART6_RX_RING_SIZE];
static volatile uint32_t uart6_rx_head;
static volatile uint32_t uart6_rx_tail;

static volatile uint32_t uart6_hw_overrun_count;
static volatile uint32_t uart6_framing_count;
static volatile uint32_t uart6_noise_count;
static volatile uint32_t uart6_parity_count;
static volatile uint32_t uart6_ring_drop_count;

static bool uart6_irq_connected;

static uint32_t uart_pclk_hz(const USART_TypeDef *uart)
{
    if (uart == USART2) {
        return UART_PCLK1_FREQ;
    }

    if ((uart == USART1) || (uart == USART6)) {
        return UART_PCLK2_FREQ;
    }

    return 0U;
}

static int uart_clock_init(const USART_TypeDef *uart)
{
    if (uart == NULL) {
        return -EINVAL;
    }

    if (uart == USART1) {
        RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
        (void)RCC->APB2ENR;
        return 0;
    }

    if (uart == USART2) {
        RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
        (void)RCC->APB1ENR;
        return 0;
    }

    if (uart == USART6) {
        RCC->APB2ENR |= RCC_APB2ENR_USART6EN;
        (void)RCC->APB2ENR;
        return 0;
    }

    return -EINVAL;
}

static int uart_gpio_init(const uart_config_t *config)
{
    int ret;

    if ((config == NULL) ||
        (config->tx_port == NULL) ||
        (config->rx_port == NULL) ||
        (config->tx_pin > 15U) ||
        (config->rx_pin > 15U) ||
        (config->tx_af > 15U) ||
        (config->rx_af > 15U)) {
        return -EINVAL;
    }

    ret = gpio_port_init(config->tx_port);
    if (ret < 0) {
        return ret;
    }

    if (config->rx_port != config->tx_port) {
        ret = gpio_port_init(config->rx_port);
        if (ret < 0) {
            return ret;
        }
    }

    ret = gpio_set_mode(config->tx_port, config->tx_pin,
                        CUSTOM_GPIO_MODE_AF);
    if (ret < 0) {
        return ret;
    }

    ret = gpio_set_mode(config->rx_port, config->rx_pin,
                        CUSTOM_GPIO_MODE_AF);
    if (ret < 0) {
        return ret;
    }

    ret = gpio_set_af(config->tx_port, config->tx_pin, config->tx_af);
    if (ret < 0) {
        return ret;
    }

    return gpio_set_af(config->rx_port, config->rx_pin, config->rx_af);
}

static int uart_set_baudrate(USART_TypeDef *uart, uint32_t baudrate)
{
    uint32_t pclk;
    uint32_t brr;

    if ((uart == NULL) || (baudrate == 0U)) {
        return -EINVAL;
    }

    pclk = uart_pclk_hz(uart);
    if (pclk == 0U) {
        return -EINVAL;
    }

    /* STM32F4 oversampling-by-16: USARTDIV = PCLK / baud. */
    brr = (uint32_t)(((uint64_t)pclk + (baudrate / 2U)) / baudrate);
    if ((brr < 16U) || (brr > 0xFFFFU)) {
        return -EINVAL;
    }

    uart->BRR = brr;
    return 0;
}

static void uart6_rx_isr(const void *arg)
{
    ARG_UNUSED(arg);

    for (;;) {
        uint32_t status = USART6->SR;
        uint32_t error_mask = USART_SR_ORE |
                              USART_SR_FE |
                              USART_SR_NE |
                              USART_SR_PE;

        if ((status & (USART_SR_RXNE | error_mask)) == 0U) {
            break;
        }

        /*
         * On STM32F4, reading SR followed by DR clears RXNE and
         * the PE/FE/NE/ORE error flags.
         */
        uint8_t value = (uint8_t)USART6->DR;

        if ((status & USART_SR_ORE) != 0U) {
            uart6_hw_overrun_count++;
        }
        if ((status & USART_SR_FE) != 0U) {
            uart6_framing_count++;
        }
        if ((status & USART_SR_NE) != 0U) {
            uart6_noise_count++;
        }
        if ((status & USART_SR_PE) != 0U) {
            uart6_parity_count++;
        }

        /* Keep valid received bytes even if ORE reports an older lost byte. */
        if (((status & USART_SR_RXNE) != 0U) &&
            ((status & (USART_SR_FE | USART_SR_NE | USART_SR_PE)) == 0U)) {
            uint32_t next = (uart6_rx_head + 1U) & UART6_RX_RING_MASK;

            if (next == uart6_rx_tail) {
                uart6_ring_drop_count++;
            } else {
                uart6_rx_ring[uart6_rx_head] = value;
                __DMB();
                uart6_rx_head = next;
            }
        }
    }
}

static void uart6_rx_irq_init(void)
{
    if (!uart6_irq_connected) {
        IRQ_CONNECT(USART6_IRQn, 2, uart6_rx_isr, NULL, 0);
        uart6_irq_connected = true;
    }

    uart6_rx_head = 0U;
    uart6_rx_tail = 0U;
    uart6_hw_overrun_count = 0U;
    uart6_framing_count = 0U;
    uart6_noise_count = 0U;
    uart6_parity_count = 0U;
    uart6_ring_drop_count = 0U;

    /* RXNE plus line-error interrupts; no DMA is used. */
    USART6->CR1 |= USART_CR1_RXNEIE | USART_CR1_PEIE;
    USART6->CR3 |= USART_CR3_EIE;
    irq_enable(USART6_IRQn);
}

int uart_init(const uart_config_t *config)
{
    int ret;

    if ((config == NULL) || (config->uart == NULL)) {
        return -EINVAL;
    }

    ret = uart_clock_init(config->uart);
    if (ret < 0) {
        return ret;
    }

    ret = uart_gpio_init(config);
    if (ret < 0) {
        return ret;
    }

    /* Disable peripheral before changing framing and baud settings. */
    config->uart->CR1 &= ~USART_CR1_UE;
    config->uart->CR1 = 0U;
    config->uart->CR2 = 0U; /* 1 stop bit */
    config->uart->CR3 = 0U; /* no HW flow control / DMA */

    ret = uart_set_baudrate(config->uart, config->baudrate);
    if (ret < 0) {
        return ret;
    }

    /* 8 data bits, no parity, oversampling x16, TX and RX enabled. */
    config->uart->CR1 = USART_CR1_TE | USART_CR1_RE;

    if (config->uart == USART6) {
        uart6_rx_irq_init();
    }

    config->uart->CR1 |= USART_CR1_UE;
    return 0;
}

int uart_transmit(USART_TypeDef *uart, const uint8_t *data, size_t len)
{
    uint32_t start;

    if ((uart == NULL) || ((data == NULL) && (len != 0U))) {
        return -EINVAL;
    }

    start = k_uptime_get_32();

    for (size_t i = 0U; i < len; ++i) {
        while ((uart->SR & USART_SR_TXE) == 0U) {
            if ((uint32_t)(k_uptime_get_32() - start) >= 1000U) {
                return -ETIMEDOUT;
            }
        }

        uart->DR = data[i];
    }

    while ((uart->SR & USART_SR_TC) == 0U) {
        if ((uint32_t)(k_uptime_get_32() - start) >= 1000U) {
            return -ETIMEDOUT;
        }
    }

    return 0;
}

int uart_rx_read(USART_TypeDef *uart, uint8_t *data, size_t max_len)
{
    size_t count = 0U;

    if ((uart != USART6) || (data == NULL) || (max_len == 0U)) {
        return -EINVAL;
    }

    while ((count < max_len) && (uart6_rx_tail != uart6_rx_head)) {
        data[count++] = uart6_rx_ring[uart6_rx_tail];
        __DMB();
        uart6_rx_tail = (uart6_rx_tail + 1U) & UART6_RX_RING_MASK;
    }

    return (int)count;
}

void uart_rx_flush(USART_TypeDef *uart)
{
    unsigned int key;

    if (uart != USART6) {
        return;
    }

    key = irq_lock();
    uart6_rx_tail = uart6_rx_head;

    /* Clear stale hardware status while the RX ISR is masked. */
    uint32_t status = USART6->SR;
    if ((status & USART_SR_ORE) != 0U) {
        uart6_hw_overrun_count++;
    }
    if ((status & USART_SR_FE) != 0U) {
        uart6_framing_count++;
    }
    if ((status & USART_SR_NE) != 0U) {
        uart6_noise_count++;
    }
    if ((status & USART_SR_PE) != 0U) {
        uart6_parity_count++;
    }
    if ((status & (USART_SR_RXNE | USART_SR_ORE |
                   USART_SR_FE | USART_SR_NE | USART_SR_PE)) != 0U) {
        volatile uint32_t discard = USART6->DR;
        ARG_UNUSED(discard);
    }

    irq_unlock(key);
}

void uart_rx_get_stats(uart_rx_stats_t *stats)
{
    if (stats == NULL) {
        return;
    }

    stats->hardware_overrun = uart6_hw_overrun_count;
    stats->framing_errors = uart6_framing_count;
    stats->noise_errors = uart6_noise_count;
    stats->parity_errors = uart6_parity_count;
    stats->ring_drops = uart6_ring_drop_count;
}

int uart_receive(USART_TypeDef *uart,
                 uint8_t *data,
                 size_t len,
                 uint32_t timeout_ms)
{
    size_t received = 0U;
    uint32_t start;

    if ((uart == NULL) || (data == NULL) || (len == 0U)) {
        return -EINVAL;
    }

    start = k_uptime_get_32();

    while (received < len) {
        if (uart == USART6) {
            int n = uart_rx_read(uart, &data[received], len - received);
            if (n > 0) {
                received += (size_t)n;
                continue;
            }
        } else if ((uart->SR & USART_SR_RXNE) != 0U) {
            data[received++] = (uint8_t)uart->DR;
            continue;
        }

        if ((uint32_t)(k_uptime_get_32() - start) >= timeout_ms) {
            return (received == 0U) ? -ETIMEDOUT : (int)received;
        }

        k_msleep(1);
    }

    return (int)received;
}
