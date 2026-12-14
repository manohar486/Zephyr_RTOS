#include "tcp_server.h"
#include "wifi.h"
#include "uart.h"

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

LOG_MODULE_REGISTER(tcp_server, LOG_LEVEL_INF);

#define ESP_LINE_SIZE       128U
#define ESP_PAYLOAD_SIZE    256U
#define RX_CHUNK_SIZE       64U
#define ESP_LINK_MAX        4U

static char esp_line[ESP_LINE_SIZE];
static size_t esp_line_len;

static char esp_payload[ESP_PAYLOAD_SIZE];
static size_t esp_payload_len;
static size_t esp_payload_remaining;
static bool esp_payload_overflow;

static uint8_t active_link;
static bool server_started;

static struct k_mutex rx_consumer_mutex;
K_MSGQ_DEFINE(tcp_command_q, sizeof(tcp_command_t), 8, 4);

static uart_rx_stats_t last_rx_stats;

static void parser_reset(void)
{
    esp_line_len = 0U;
    esp_payload_len = 0U;
    esp_payload_remaining = 0U;
    esp_payload_overflow = false;
    active_link = 0U;
}

static bool parse_ipd_header(const char *line,
                             uint8_t *link_id,
                             size_t *payload_len)
{
    unsigned int id;
    unsigned int len;

    if (sscanf(line, "+IPD,%u,%u", &id, &len) == 2) {
        if (id > ESP_LINK_MAX) {
            return false;
        }

        *link_id = (uint8_t)id;
        *payload_len = (size_t)len;
        return true;
    }

    if (sscanf(line, "+IPD,%u", &len) == 1) {
        *link_id = 0U;
        *payload_len = (size_t)len;
        return true;
    }

    return false;
}

static void queue_payload_commands(void)
{
    size_t pos = 0U;

    if (esp_payload_overflow) {
        LOG_WRN("Dropping oversized ESP8266 TCP payload");
        esp_payload_len = 0U;
        esp_payload_overflow = false;
        return;
    }

    while (pos < esp_payload_len) {
        size_t start;
        size_t command_len;
        tcp_command_t cmd;

        while ((pos < esp_payload_len) &&
               ((esp_payload[pos] == '\r') ||
                (esp_payload[pos] == '\n'))) {
            ++pos;
        }

        start = pos;

        while ((pos < esp_payload_len) &&
               (esp_payload[pos] != '\r') &&
               (esp_payload[pos] != '\n')) {
            ++pos;
        }

        command_len = pos - start;
        if (command_len == 0U) {
            continue;
        }

        if (command_len >= sizeof(cmd.text)) {
            LOG_WRN("Dropping TCP command: length %u exceeds limit",
                    (unsigned int)command_len);
            continue;
        }

        cmd.link_id = active_link;
        memcpy(cmd.text, &esp_payload[start], command_len);
        cmd.text[command_len] = '\0';

        if (k_msgq_put(&tcp_command_q, &cmd, K_NO_WAIT) != 0) {
            LOG_ERR("TCP command queue full; command dropped");
        } else {
            LOG_INF("TCP command queued: %s", cmd.text);
        }
    }

    esp_payload_len = 0U;
}

static void parser_feed(uint8_t ch)
{
    if (esp_payload_remaining > 0U) {
        if (esp_payload_len < (sizeof(esp_payload) - 1U)) {
            esp_payload[esp_payload_len++] = (char)ch;
        } else {
            esp_payload_overflow = true;
        }

        --esp_payload_remaining;

        if (esp_payload_remaining == 0U) {
            queue_payload_commands();
        }
        return;
    }

    if (ch == ':') {
        uint8_t link_id;
        size_t payload_len;

        esp_line[esp_line_len] = '\0';

        if (parse_ipd_header(esp_line, &link_id, &payload_len)) {
            active_link = link_id;
            esp_payload_len = 0U;
            esp_payload_remaining = payload_len;
            esp_payload_overflow = false;
            esp_line_len = 0U;

            if (payload_len == 0U) {
                esp_payload_remaining = 0U;
            }
            return;
        }
    }

    if (ch == '\n') {
        esp_line[esp_line_len] = '\0';

        if (strstr(esp_line, ",CONNECT") != NULL) {
            LOG_INF("ESP8266 TCP client connected: %s", esp_line);
        } else if (strstr(esp_line, ",CLOSED") != NULL) {
            LOG_INF("ESP8266 TCP client disconnected: %s", esp_line);
        } else if ((esp_line_len > 0U) &&
                   (strstr(esp_line, "WIFI") != NULL)) {
            LOG_INF("ESP8266 event: %s", esp_line);
        }

        esp_line_len = 0U;
        return;
    }

    if (ch == '\r') {
        return;
    }

    if (esp_line_len < (sizeof(esp_line) - 1U)) {
        esp_line[esp_line_len++] = (char)ch;
    } else {
        /* Invalid/oversized line: reset and wait for the next line. */
        esp_line_len = 0U;
    }
}

static int wait_for_text_locked(const char *wanted, uint32_t timeout_ms)
{
    char seen[128] = {0};
    uint8_t chunk[RX_CHUNK_SIZE];
    size_t used = 0U;
    int64_t start = k_uptime_get();

    while ((k_uptime_get() - start) < (int64_t)timeout_ms) {
        int count = uart_rx_read(USART6, chunk, sizeof(chunk));

        if (count < 0) {
            return count;
        }

        if (count > 0) {
            bool matched = false;
            bool command_error = false;

            for (int i = 0; i < count; ++i) {
                uint8_t ch = chunk[i];

                /*
                 * Preserve all bytes in the chunk, including any +IPD
                 * packet that follows the prompt or SEND OK token.
                 */
                parser_feed(ch);

                if (used < (sizeof(seen) - 1U)) {
                    seen[used++] = (char)ch;
                } else {
                    memmove(seen, seen + 1U, sizeof(seen) - 2U);
                    seen[sizeof(seen) - 2U] = (char)ch;
                }
                seen[used] = '\0';

                if (strstr(seen, wanted) != NULL) {
                    matched = true;
                }

                if ((strstr(seen, "\r\nERROR\r\n") != NULL) ||
                    (strstr(seen, "\nERROR\r\n") != NULL) ||
                    (strstr(seen, "SEND FAIL") != NULL) ||
                    (strstr(seen, "link is not valid") != NULL)) {
                    command_error = true;
                }
            }

            if (command_error) {
                return -EIO;
            }
            if (matched) {
                return 0;
            }
        } else {
            k_msleep(1);
        }
    }

    return -ETIMEDOUT;
}

int tcp_server_start(uint16_t port)
{
    char response[ESP_RESPONSE_SIZE];
    char command[48];
    int ret;

    if (port == 0U) {
        return -EINVAL;
    }

    if (server_started) {
        return -EALREADY;
    }

    k_mutex_init(&rx_consumer_mutex);
    parser_reset();
    uart_rx_get_stats(&last_rx_stats);

    ret = wifi_send_command("AT+CIPMUX=1",
                            response,
                            sizeof(response),
                            5000U);
    if (ret != 0) {
        return ret;
    }

    int length = snprintf(command, sizeof(command),
                          "AT+CIPSERVER=1,%u",
                          (unsigned int)port);
    if ((length < 0) || ((size_t)length >= sizeof(command))) {
        return -EINVAL;
    }

    ret = wifi_send_command(command,
                            response,
                            sizeof(response),
                            5000U);
    if (ret != 0) {
        return ret;
    }

    /* Establish a clean diagnostic baseline after the setup AT commands. */
    uart_rx_get_stats(&last_rx_stats);

    server_started = true;
    LOG_INF("[TCP] TCP server ready on port %u", (unsigned int)port);
    return 0;
}

void tcp_server_process(void)
{
    uint8_t chunk[RX_CHUNK_SIZE];
    uart_rx_stats_t stats;

    if (!server_started) {
        return;
    }

    k_mutex_lock(&rx_consumer_mutex, K_FOREVER);

    uart_rx_get_stats(&stats);
    if ((stats.hardware_overrun != last_rx_stats.hardware_overrun) ||
        (stats.ring_drops != last_rx_stats.ring_drops) ||
        (stats.framing_errors != last_rx_stats.framing_errors) ||
        (stats.noise_errors != last_rx_stats.noise_errors) ||
        (stats.parity_errors != last_rx_stats.parity_errors)) {
        LOG_WRN("USART6 RX errors: ORE=%u FE=%u NE=%u PE=%u ring_drops=%u",
                stats.hardware_overrun,
                stats.framing_errors,
                stats.noise_errors,
                stats.parity_errors,
                stats.ring_drops);
        parser_reset();
        last_rx_stats = stats;
    }

    for (;;) {
        int count = uart_rx_read(USART6, chunk, sizeof(chunk));

        if (count <= 0) {
            break;
        }

        for (int i = 0; i < count; ++i) {
            parser_feed(chunk[i]);
        }
    }

    k_mutex_unlock(&rx_consumer_mutex);
}

int tcp_server_get_command(tcp_command_t *command, k_timeout_t timeout)
{
    if (command == NULL) {
        return -EINVAL;
    }

    return k_msgq_get(&tcp_command_q, command, timeout);
}

int tcp_server_send_response(uint8_t link_id, const char *response)
{
    char command[48];
    size_t response_len;
    int length;
    int ret;

    if ((response == NULL) || (link_id > ESP_LINK_MAX)) {
        return -EINVAL;
    }

    response_len = strlen(response);
    if (response_len == 0U) {
        return 0;
    }

    length = snprintf(command, sizeof(command),
                      "AT+CIPSEND=%u,%u\r\n",
                      (unsigned int)link_id,
                      (unsigned int)response_len);
    if ((length < 0) || ((size_t)length >= sizeof(command))) {
        return -EINVAL;
    }

    k_mutex_lock(&rx_consumer_mutex, K_FOREVER);

    ret = uart_transmit(USART6,
                        (const uint8_t *)command,
                        (size_t)length);

    if (ret == 0) {
        ret = wait_for_text_locked(">", 5000U);
    }

    if (ret == 0) {
        ret = uart_transmit(USART6,
                            (const uint8_t *)response,
                            response_len);
    }

    if (ret == 0) {
        ret = wait_for_text_locked("SEND OK", 5000U);
    }

    k_mutex_unlock(&rx_consumer_mutex);

    if (ret != 0) {
        LOG_ERR("TCP response failed for link %u: %d",
                (unsigned int)link_id, ret);
    } else {
        LOG_INF("TCP response sent to link %u", (unsigned int)link_id);
    }

    return ret;
}
