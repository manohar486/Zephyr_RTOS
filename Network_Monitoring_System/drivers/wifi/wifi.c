#include "wifi.h"
#include "uart.h"

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <stdint.h>
#include <stdbool.h>

LOG_MODULE_REGISTER(wifi_driver, LOG_LEVEL_INF);

#define WIFI_RX_CHUNK_SIZE 64U
#define WIFI_RESPONSE_QUIET_MS 150U

static void debug_print(const char *message)
{
    if (message != NULL) {
        (void)uart_transmit(ESP_DEBUG_UART,
                            (const uint8_t *)message,
                            strlen(message));
    }
}

static bool response_has_ok(const char *response)
{
    if (response == NULL) {
        return false;
    }

    return (strncmp(response, "OK\r\n", 4U) == 0) ||
           (strstr(response, "\r\nOK\r\n") != NULL) ||
           (strstr(response, "\nOK\r\n") != NULL);
}

static bool response_has_error(const char *response)
{
    return (response != NULL) &&
           ((strstr(response, "ERROR") != NULL) ||
            (strstr(response, "FAIL") != NULL));
}

int wifi_send_command(const char *command,
                      char *response,
                      size_t response_size,
                      uint32_t timeout_ms)
{
    char tx_buffer[256];
    uint8_t rx_chunk[WIFI_RX_CHUNK_SIZE];
    size_t rx_index = 0U;
    bool got_ok = false;
    bool response_overflow = false;
    int64_t start_time;
    int64_t last_rx_time;
    int length;
    int tx_ret;
    uart_rx_stats_t stats_before;
    uart_rx_stats_t stats_after;

    if ((command == NULL) || (response == NULL) ||
        (response_size < 2U) || (timeout_ms == 0U)) {
        return -EINVAL;
    }

    length = snprintf(tx_buffer, sizeof(tx_buffer), "%s\r\n", command);
    if ((length < 0) || ((size_t)length >= sizeof(tx_buffer))) {
        return -EINVAL;
    }

    response[0] = '\0';

    /*
     * The USART6 RX interrupt owns DR. Never read USART6->SR/DR here.
     * Drop only stale bytes left from the previous completed command.
     */
    uart_rx_flush(ESP_WIFI_UART);
    uart_rx_get_stats(&stats_before);

    debug_print("\r\nSending ESP8266 Command...\r\n");

    tx_ret = uart_transmit(ESP_WIFI_UART,
                           (const uint8_t *)tx_buffer,
                           (size_t)length);
    if (tx_ret != 0) {
        return tx_ret;
    }

    start_time = k_uptime_get();
    last_rx_time = start_time;

    while ((k_uptime_get() - start_time) < (int64_t)timeout_ms) {
        int count = uart_rx_read(ESP_WIFI_UART,
                                 rx_chunk,
                                 sizeof(rx_chunk));

        if (count < 0) {
            return count;
        }

        if (count > 0) {
            last_rx_time = k_uptime_get();

            for (int i = 0; i < count; ++i) {
                if (rx_index < (response_size - 1U)) {
                    response[rx_index++] = (char)rx_chunk[i];
                    response[rx_index] = '\0';
                } else {
                    response_overflow = true;
                }
            }

            if (response_has_error(response)) {
                break;
            }

            if (response_has_ok(response)) {
                got_ok = true;
            }

            continue;
        }

        /*
         * ESP-AT may emit asynchronous Wi-Fi notifications before OK.
         * Wait for a quiet interval after OK so the complete response
         * is collected before returning to the caller.
         */
        if (got_ok &&
            ((k_uptime_get() - last_rx_time) >= WIFI_RESPONSE_QUIET_MS)) {
            break;
        }

        k_msleep(1);
    }

    response[rx_index] = '\0';

    uart_rx_get_stats(&stats_after);

    debug_print("\r\nESP8266 Response:\r\n");
    if (rx_index > 0U) {
        (void)uart_transmit(ESP_DEBUG_UART,
                            (const uint8_t *)response,
                            rx_index);
    } else {
        debug_print("No response received");
    }
    debug_print("\r\n");

    if ((stats_after.hardware_overrun != stats_before.hardware_overrun) ||
        (stats_after.framing_errors != stats_before.framing_errors) ||
        (stats_after.noise_errors != stats_before.noise_errors) ||
        (stats_after.parity_errors != stats_before.parity_errors)) {
        LOG_WRN("USART6 errors during command: ORE=%u FE=%u NE=%u PE=%u",
                stats_after.hardware_overrun -
                    stats_before.hardware_overrun,
                stats_after.framing_errors -
                    stats_before.framing_errors,
                stats_after.noise_errors -
                    stats_before.noise_errors,
                stats_after.parity_errors -
                    stats_before.parity_errors);
    }

    if (stats_after.ring_drops != stats_before.ring_drops) {
        LOG_ERR("USART6 RX ring dropped %u bytes",
                stats_after.ring_drops - stats_before.ring_drops);
    }

    if (response_overflow) {
        LOG_ERR("ESP8266 response exceeded buffer (%u bytes)",
                (unsigned int)response_size);
        return -ENOSPC;
    }

    if (response_has_error(response)) {
        return -EIO;
    }

    if (got_ok) {
        return 0;
    }

    LOG_ERR("ESP8266 command timed out: %s", command);
    return -ETIMEDOUT;
}

int wifi_set_station_mode(void)
{
    char response[ESP_RESPONSE_SIZE];

    debug_print("\r\nConfiguring Wi-Fi Station Mode...\r\n");

    int ret = wifi_send_command("AT+CWMODE=1",
                                response,
                                sizeof(response),
                                5000U);

    if (ret == 0) {
        debug_print("Station Mode Configuration Successful\r\n");
    } else {
        debug_print("Station Mode Configuration Failed\r\n");
    }

    return ret;
}

int wifi_connect(const char *ssid, const char *password)
{
    char command[256];
    char response[ESP_RESPONSE_SIZE];
    int length;

    if ((ssid == NULL) || (password == NULL)) {
        return -EINVAL;
    }

    length = snprintf(command, sizeof(command),
                      "AT+CWJAP=\"%s\",\"%s\"", ssid, password);
    if ((length < 0) || ((size_t)length >= sizeof(command))) {
        return -EINVAL;
    }

    debug_print("\r\nConnecting ESP8266 to Wi-Fi...\r\n");

    int ret = wifi_send_command(command,
                                response,
                                sizeof(response),
                                30000U);

    if (ret == 0) {
        debug_print("\r\nWi-Fi association command successful\r\n");
        return 0;
    }

    /*
     * Some ESP-AT builds report ALREADY CONNECTED instead of OK when
     * the module was associated before this command. Verify the actual
     * station IP before declaring the association failed.
     */
    char current_ip[32];
    if (wifi_get_ip(current_ip, sizeof(current_ip)) == 0) {
        LOG_WRN("CWJAP returned %d, but ESP8266 already has IP %s",
                ret, current_ip);
        return 0;
    }

    debug_print("\r\nWi-Fi Connection Failed\r\n");
    return ret;
}

int wifi_get_ip(char *ip_address, size_t ip_size)
{
    char response[ESP_RESPONSE_SIZE];
    char *sta_ip;
    char *start;
    char *end;
    size_t ip_length;
    int ret;

    if ((ip_address == NULL) || (ip_size < 8U)) {
        return -EINVAL;
    }

    ip_address[0] = '\0';
    debug_print("\r\nGetting ESP8266 IP Address...\r\n");

    ret = wifi_send_command("AT+CIFSR",
                            response,
                            sizeof(response),
                            8000U);
    if (ret != 0) {
        return ret;
    }

    sta_ip = strstr(response, "+CIFSR:STAIP,");
    if (sta_ip == NULL) {
        LOG_ERR("AT+CIFSR response did not contain STAIP");
        return -EIO;
    }

    start = strchr(sta_ip, '"');
    if (start == NULL) {
        return -EIO;
    }
    ++start;

    end = strchr(start, '"');
    if (end == NULL) {
        return -EIO;
    }

    ip_length = (size_t)(end - start);
    if ((ip_length == 0U) || (ip_length >= ip_size)) {
        return -ENOSPC;
    }

    memcpy(ip_address, start, ip_length);
    ip_address[ip_length] = '\0';

    if (strcmp(ip_address, "0.0.0.0") == 0) {
        ip_address[0] = '\0';
        return -ENETUNREACH;
    }

    debug_print("\r\nESP8266 IP Address: ");
    debug_print(ip_address);
    debug_print("\r\n");

    return 0;
}
