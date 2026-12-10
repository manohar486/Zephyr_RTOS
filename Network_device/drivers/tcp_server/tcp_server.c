#include "tcp_server.h"
#include "wifi.h"
#include "led.h"

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <zephyr/irq.h>
#include <zephyr/sys/util.h>

#define TCP_UART                 ESP_WIFI_UART
#define TCP_DEBUG_UART           ESP_DEBUG_UART
#define ESP_LINE_BUFFER_SIZE     96U
#define TCP_MESSAGE_BUFFER_SIZE  256U
#define USART6_RX_RING_SIZE      1024U
#define USART6_RX_RING_MASK      (USART6_RX_RING_SIZE - 1U)

static char esp_line[ESP_LINE_BUFFER_SIZE];
static size_t esp_line_length;
static size_t ipd_payload_remaining;
static char tcp_message[TCP_MESSAGE_BUFFER_SIZE];
static size_t tcp_message_length;
static bool tcp_message_overflow;

/* ISR producer, application-thread consumer. One slot remains unused. */
static uint8_t usart6_rx_ring[USART6_RX_RING_SIZE];
static volatile uint16_t usart6_rx_head;
static volatile uint16_t usart6_rx_tail;
static volatile uint32_t usart6_rx_errors;
static volatile uint32_t usart6_rx_dropped;
static uint32_t reported_rx_errors;
static uint32_t reported_rx_dropped;
static bool usart6_irq_connected;

static void debug_print(const char *text)
{
    uart_transmit(TCP_DEBUG_UART, (const uint8_t *)text, strlen(text));
}

static void usart6_rx_isr(const void *arg)
{
    ARG_UNUSED(arg);

    while ((USART6->SR & (1U << 5)) != 0U) {
        uint32_t status = USART6->SR;
        uint8_t byte = (uint8_t)USART6->DR; /* SR then DR clears PE/FE/NE/ORE. */

        if ((status & 0x0FU) != 0U) {
            ++usart6_rx_errors;
            continue;
        }

        uint16_t next = (uint16_t)((usart6_rx_head + 1U) & USART6_RX_RING_MASK);
        if (next == usart6_rx_tail) {
            ++usart6_rx_dropped;
            continue;
        }

        usart6_rx_ring[usart6_rx_head] = byte;
        __DMB();
        usart6_rx_head = next;
    }
}

static void usart6_rx_irq_init(void)
{
    if (!usart6_irq_connected) {
        IRQ_CONNECT(USART6_IRQn, 2, usart6_rx_isr, NULL, 0);
        irq_enable(USART6_IRQn);
        usart6_irq_connected = true;
    }

    usart6_rx_head = 0U;
    usart6_rx_tail = 0U;
    usart6_rx_errors = 0U;
    usart6_rx_dropped = 0U;
    reported_rx_errors = 0U;
    reported_rx_dropped = 0U;

    /* Enable USART6 RX-not-empty interrupt. */
    USART6->CR1 |= (1U << 5);
}

static void parser_reset(void)
{
    esp_line_length = 0U;
    ipd_payload_remaining = 0U;
    tcp_message_length = 0U;
    tcp_message_overflow = false;
    memset(esp_line, 0, sizeof(esp_line));
    memset(tcp_message, 0, sizeof(tcp_message));
}

static bool parse_decimal(const char **cursor, size_t *value)
{
    const char *p = *cursor;
    size_t result = 0U;
    bool found_digit = false;

    while (*p >= '0' && *p <= '9') {
        size_t digit = (size_t)(*p - '0');
        if (result > (SIZE_MAX - digit) / 10U) {
            return false;
        }
        result = result * 10U + digit;
        found_digit = true;
        ++p;
    }

    if (!found_digit) {
        return false;
    }

    *cursor = p;
    *value = result;
    return true;
}

/* Accept +IPD,<length>: and +IPD,<link_id>,<length>:. */
static bool parse_ipd_header(const char *header, size_t *payload_length)
{
    const char *p;
    size_t first;
    size_t second;

    if (strncmp(header, "+IPD,", 5U) != 0) {
        return false;
    }

    p = header + 5U;
    if (!parse_decimal(&p, &first)) {
        return false;
    }

    if (*p == ',') {
        ++p;
        if (!parse_decimal(&p, &second) || *p != '\0') {
            return false;
        }
        *payload_length = second;
    } else if (*p == '\0') {
        *payload_length = first;
    } else {
        return false;
    }

    return true;
}

static void print_completed_tcp_message(void)
{
    static const char prefix[] = "\r\nReceived Command: ";

    char response[128];
    size_t length = tcp_message_length;

    if (tcp_message_overflow) {

        debug_print("\r\nERROR: Command too long\r\n");

    } else if (length > 0U) {

        /* Remove CR from CRLF */
        if (tcp_message[length - 1U] == '\r') {
            length--;
        }

        tcp_message[length] = '\0';

        if (length > 0U) {

            /* Display received command */
            uart_transmit(TCP_DEBUG_UART,
                          (const uint8_t *)prefix,
                          sizeof(prefix) - 1U);

            uart_transmit(TCP_DEBUG_UART,
                          (const uint8_t *)tcp_message,
                          length);

            debug_print("\r\n");

            /* Execute the command */
            if (led_process_command(tcp_message,
                                    response,
                                    sizeof(response)) == 0) {

                debug_print(response);

            } else {

                debug_print("Command not recognized\r\n");
            }
        }
    }

    /* Clear message buffer for next command */
    tcp_message_length = 0U;
    tcp_message_overflow = false;

    memset(tcp_message, 0, sizeof(tcp_message));
}
static void feed_application_byte(uint8_t byte)
{
    if (byte == '\n') {
        print_completed_tcp_message();
        return;
    }

    if (tcp_message_overflow) {
        return;
    }

    if (tcp_message_length < sizeof(tcp_message) - 1U) {
        tcp_message[tcp_message_length++] = (char)byte;
    } else {
        tcp_message_overflow = true;
    }
}

static void process_esp_status_line(const char *line)
{
    if (strstr(line, ",CONNECT") != NULL || strcmp(line, "CONNECT") == 0) {
        debug_print("\r\nTCP Client Connected\r\n");
    } else if (strstr(line, ",CLOSED") != NULL || strcmp(line, "CLOSED") == 0) {
        debug_print("\r\nTCP Client Disconnected\r\n");
    } else if (strstr(line, "WIFI DISCONNECT") != NULL) {
        debug_print("\r\nWARNING: ESP8266 Wi-Fi disconnected\r\n");
    }
}

static void parser_feed_byte(uint8_t byte)
{
    if (ipd_payload_remaining > 0U) {
        feed_application_byte(byte);
        --ipd_payload_remaining;
        return;
    }

    if (byte == ':') {
        size_t payload_length;
        esp_line[esp_line_length] = '\0';

        if (parse_ipd_header(esp_line, &payload_length)) {
            ipd_payload_remaining = payload_length;
            esp_line_length = 0U;
            memset(esp_line, 0, sizeof(esp_line));
            return;
        }
    }

    if (byte == '\n') {
        esp_line[esp_line_length] = '\0';
        process_esp_status_line(esp_line);
        esp_line_length = 0U;
        memset(esp_line, 0, sizeof(esp_line));
        return;
    }

    if (byte == '\r') {
        return;
    }

    if (esp_line_length < sizeof(esp_line) - 1U) {
        esp_line[esp_line_length++] = (char)byte;
    } else {
        esp_line_length = 0U;
        memset(esp_line, 0, sizeof(esp_line));
    }
}

int tcp_server_start(uint16_t port)
{
    char response[ESP_RESPONSE_SIZE];
    char command[48];
    int ret;

    debug_print("\r\nStarting ESP8266 TCP server...\r\n");

    ret = wifi_send_command("AT+CIPMUX=1", response, sizeof(response), 5000U);
    if (ret != 0) {
        debug_print("ERROR: AT+CIPMUX=1 failed\r\n");
        return ret;
    }

    (void)snprintf(command, sizeof(command), "AT+CIPSERVER=1,%u",
                   (unsigned int)port);
    ret = wifi_send_command(command, response, sizeof(response), 5000U);
    if (ret != 0) {
        debug_print("ERROR: AT+CIPSERVER failed\r\n");
        return ret;
    }

    parser_reset();
    usart6_rx_irq_init();
    debug_print("TCP Server Ready\r\n");
    return 0;
}

void tcp_server_process(void)
{
    /*
     * USART6 RX is captured by an interrupt into a ring buffer. This keeps
     * incoming ESP8266 bytes safe while the main thread prints on USART1.
     */
    while (usart6_rx_tail != usart6_rx_head) {
        uint8_t byte = usart6_rx_ring[usart6_rx_tail];
        __DMB();
        usart6_rx_tail = (uint16_t)((usart6_rx_tail + 1U) & USART6_RX_RING_MASK);
        parser_feed_byte(byte);
    }

    if (usart6_rx_errors != reported_rx_errors) {
        reported_rx_errors = usart6_rx_errors;
        parser_reset();
        debug_print("\r\nWARNING: USART6 RX error; parser resynchronized\r\n");
    }

    if (usart6_rx_dropped != reported_rx_dropped) {
        reported_rx_dropped = usart6_rx_dropped;
        parser_reset();
        debug_print("\r\nERROR: USART6 RX ring full; bytes dropped, parser resynchronized\r\n");
    }
}
