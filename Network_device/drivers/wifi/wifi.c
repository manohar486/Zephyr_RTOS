#include "wifi.h"

#include <zephyr/kernel.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>

/* Debug output through USART1 */

static void debug_print(const char *message)
{
    uart_transmit(ESP_DEBUG_UART,
                  (const uint8_t *)message,
                  strlen(message));
}

/* Send AT command and receive ESP8266 response */

int wifi_send_command(const char *command,
                      char *response,
                      size_t response_size,
                      uint32_t timeout_ms)
{
    if (command == NULL ||
        response == NULL ||
        response_size < 2)
    {
        return -EINVAL;
    }

    size_t tx_index = 0;
    size_t rx_index = 0;

    uint32_t sr;
    uint32_t errors = 0;

    int64_t start;
    int64_t last_tx;

    /* Add CRLF to command */

    char tx_buffer[256];

    int length = snprintf(tx_buffer,
                          sizeof(tx_buffer),
                          "%s\r\n",
                          command);

    if (length < 0 || length >= sizeof(tx_buffer))
    {
        return -EINVAL;
    }

    memset(response, 0, response_size);

    /* Clear old UART data */

    sr = ESP_WIFI_UART->SR;

    if (sr & ((1U << 5) | 0x0FU))
    {
        volatile uint32_t dummy = ESP_WIFI_UART->DR;
        (void)dummy;
    }

    start = k_uptime_get();

    last_tx = start - 5;

    debug_print("\r\nSending ESP8266 Command...\r\n");

    /*
     * Same simultaneous TX/RX polling
     * mechanism as your working UART test.
     */

    while ((k_uptime_get() - start) < timeout_ms)
    {
        sr = ESP_WIFI_UART->SR;

        errors |= (sr & 0x0FU);

        /* Receive ESP8266 data */

        if (sr & ((1U << 5) | 0x0FU))
        {
            uint8_t data = (uint8_t)ESP_WIFI_UART->DR;

            if (sr & (1U << 5))
            {
                if (rx_index < response_size - 1)
                {
                    response[rx_index++] = data;
                    response[rx_index] = '\0';
                }
            }
        }

        /* Transmit command with 5 ms delay */

        if (tx_index < (size_t)length)
        {
            if ((sr & (1U << 7)) &&
                ((k_uptime_get() - last_tx) >= 5))
            {
                ESP_WIFI_UART->DR = tx_buffer[tx_index++];

                last_tx = k_uptime_get();
            }
        }

        /*
         * Stop after receiving terminal response.
         * Keep receiving for another 100 ms
         * to collect remaining response bytes.
         */

        if (tx_index == (size_t)length)
        {
            if (strstr(response, "\r\nOK\r\n") != NULL ||
                strstr(response, "\r\nERROR\r\n") != NULL ||
                strstr(response, "FAIL") != NULL)
            {
                if ((k_uptime_get() - start) >= 100)
                {
                    break;
                }
            }
        }
    }

    /* Wait until final transmission completes */

    while (!(ESP_WIFI_UART->SR & (1U << 6)))
    {
    }

    response[rx_index] = '\0';

    /* Display received response */

    debug_print("\r\nESP8266 Response:\r\n");

    if (rx_index > 0)
    {
        uart_transmit(ESP_DEBUG_UART,
                      (const uint8_t *)response,
                      rx_index);
    }
    else
    {
        debug_print("No response received");
    }

    debug_print("\r\n");

if (errors != 0)
{
    char error_msg[80];

    snprintf(error_msg, sizeof(error_msg),
             "UART ERROR FLAGS: 0x%02lX\r\n",
             (unsigned long)errors);

    debug_print(error_msg);

    if (errors & (1U << 0))
        debug_print("Parity Error (PE)\r\n");

    if (errors & (1U << 1))
        debug_print("Framing Error (FE)\r\n");

    if (errors & (1U << 2))
        debug_print("Noise Error (NE)\r\n");

    if (errors & (1U << 3))
        debug_print("Overrun Error (ORE)\r\n");
}
    if (strstr(response, "ERROR") != NULL ||
        strstr(response, "FAIL") != NULL)
    {
        return -EIO;
    }

    if (strstr(response, "OK") != NULL)
    {
        return 0;
    }

    return -ETIMEDOUT;
}


/* Configure Station Mode */

int wifi_set_station_mode(void)
{
    char response[ESP_RESPONSE_SIZE];

    debug_print("\r\nConfiguring Wi-Fi Station Mode...\r\n");

    int ret = wifi_send_command(
        "AT+CWMODE=1",
        response,
        sizeof(response),
        3000
    );

    if (ret == 0)
    {
        debug_print("Station Mode Configuration Successful\r\n");
        return 0;
    }

    debug_print("Station Mode Configuration Failed\r\n");

    return ret;
}


/* Connect ESP8266 to Wi-Fi */

int wifi_connect(const char *ssid,
                 const char *password)
{
    char command[256];

    char response[ESP_RESPONSE_SIZE];

    if (ssid == NULL || password == NULL)
    {
        return -EINVAL;
    }

    snprintf(command,
             sizeof(command),
             "AT+CWJAP=\"%s\",\"%s\"",
             ssid,
             password);

    debug_print("\r\nConnecting ESP8266 to Wi-Fi...\r\n");

    int ret = wifi_send_command(
        command,
        response,
        sizeof(response),
        30000
    );

    if (ret == 0 &&
        strstr(response, "WIFI GOT IP") != NULL)
    {
        debug_print("\r\nWi-Fi Connected Successfully!\r\n");
        return 0;
    }

    debug_print("\r\nWi-Fi Connection Failed\r\n");

    return -EIO;
}


/* Obtain ESP8266 IP address */

int wifi_get_ip(char *ip_address,
                size_t ip_size)
{
    char response[ESP_RESPONSE_SIZE];

    if (ip_address == NULL || ip_size == 0)
    {
        return -EINVAL;
    }

    memset(ip_address, 0, ip_size);

    debug_print("\r\nGetting ESP8266 IP Address...\r\n");

    int ret = wifi_send_command(
        "AT+CIFSR",
        response,
        sizeof(response),
        5000
    );

    if (ret != 0)
    {
        return ret;
    }

    char *sta_ip = strstr(response, "+CIFSR:STAIP,");

    if (sta_ip == NULL)
    {
        return -EIO;
    }

    char *start = strchr(sta_ip, '"');

    if (start == NULL)
    {
        return -EIO;
    }

    start++;

    char *end = strchr(start, '"');

    if (end == NULL)
    {
        return -EIO;
    }

    size_t length = end - start;

    if (length >= ip_size)
    {
        return -ENOSPC;
    }

    memcpy(ip_address, start, length);

    ip_address[length] = '\0';

    debug_print("\r\nESP8266 IP Address: ");
    debug_print(ip_address);
    debug_print("\r\n");

    return 0;
}
