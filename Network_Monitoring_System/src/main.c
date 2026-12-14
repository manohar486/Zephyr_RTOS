#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <stm32f4xx.h>
#include <errno.h>

#include "uart.h"
#include "wifi.h"
#include "tcp_server.h"
#include "app_led.h"
#include "display_ui.h"
#include "app_messages.h"

LOG_MODULE_REGISTER(network_monitor, LOG_LEVEL_INF);

#define WIFI_SSID              "Ms"
#define WIFI_PASSWORD          "12345678"
#define TCP_PORT               8080U
#define WIFI_CONNECT_ATTEMPTS  3U

/* USART1: USB-TTL / Minicom debug console. Keep Minicom at 115200 8N1. */
static const uart_config_t uart1_cfg = {
    .uart = USART1,
    .tx_port = GPIOA,
    .rx_port = GPIOA,
    .tx_pin = 9,
    .rx_pin = 10,
    .tx_af = 7,
    .rx_af = 7,
    .baudrate = 115200U
};

/* USART6: ESP8266 UART. ESP8266 AT firmware must also be at 115200 8N1. */
static const uart_config_t uart6_cfg = {
    .uart = USART6,
    .tx_port = GPIOC,
    .rx_port = GPIOC,
    .tx_pin = 6,
    .rx_pin = 7,
    .tx_af = 8,
    .rx_af = 8,
    .baudrate = 115200U
};

K_MSGQ_DEFINE(sensor_request_q, sizeof(sensor_request_t), 4, 4);
K_MSGQ_DEFINE(sensor_response_q, sizeof(sensor_response_t), 4, 4);
K_MSGQ_DEFINE(display_message_q, sizeof(display_message_t), 4, 4);

K_THREAD_STACK_DEFINE(network_stack, 2048);
static struct k_thread network_t;

K_THREAD_STACK_DEFINE(command_stack, 4096);
static struct k_thread command_t;

K_THREAD_STACK_DEFINE(sensor_stack, 2048);
static struct k_thread sensor_t;

K_THREAD_STACK_DEFINE(display_stack, 3072);
static struct k_thread display_t;

void command_thread(void *, void *, void *);
void sensor_thread(void *, void *, void *);

static void network_thread(void *a, void *b, void *c)
{
    ARG_UNUSED(a);
    ARG_UNUSED(b);
    ARG_UNUSED(c);

    for (;;) {
        tcp_server_process();
        k_msleep(1);
    }
}

static void display_thread(void *a, void *b, void *c)
{
    ARG_UNUSED(a);
    ARG_UNUSED(b);
    ARG_UNUSED(c);

    for (;;) {
        display_message_t message;

        if (k_msgq_get(&display_message_q, &message, K_FOREVER) == 0) {
            int ret = display_ui_render(&message);

            if (ret == 0) {
                LOG_INF("LCD updated for display mode %d", message.mode);
            } else {
                LOG_ERR("LCD update failed: %d", ret);
            }
        }
    }
}

static void halt(const char *reason)
{
    LOG_ERR("FATAL: %s", reason);

    while (true) {
        k_sleep(K_SECONDS(1));
    }
}

static int wifi_connect_and_get_ip(char *ip, size_t ip_size)
{
    int ret = -EIO;

    for (unsigned int attempt = 1U;
         attempt <= WIFI_CONNECT_ATTEMPTS;
         ++attempt) {
        LOG_INF("Wi-Fi connection attempt %u/%u",
                attempt, WIFI_CONNECT_ATTEMPTS);

        ret = wifi_connect(WIFI_SSID, WIFI_PASSWORD);
        if (ret == 0) {
            ret = wifi_get_ip(ip, ip_size);
            if (ret == 0) {
                return 0;
            }

            LOG_WRN("Wi-Fi connected but IP query failed: %d", ret);
        } else {
            LOG_WRN("Wi-Fi association attempt failed: %d", ret);
        }

        if (attempt < WIFI_CONNECT_ATTEMPTS) {
            k_sleep(K_SECONDS(2));
        }
    }

    return ret;
}

int main(void)
{
    char response[ESP_RESPONSE_SIZE];
    char ip[32];
    int ret;

    ret = uart_init(&uart1_cfg);
    if (ret != 0) {
        return ret;
    }

    LOG_INF("STM32F401 network monitor starting");

    ret = uart_init(&uart6_cfg);
    if (ret != 0) {
        halt("USART6 initialization failed");
    }

    ret = app_led_init();
    if (ret != 0) {
        halt("LED GPIO initialization failed");
    }

    ret = display_ui_init();
    if (ret != 0) {
        halt("ILI9341 initialization failed");
    }

    LOG_INF("USART1/USART6 at 115200; PB13/PB14 LEDs and ILI9341 initialized");
    k_msleep(500);

    ret = wifi_send_command("AT", response, sizeof(response), 3000U);
    if (ret != 0) {
        halt("ESP8266 AT check failed");
    }

    LOG_INF("ESP8266 AT communication successful");

    ret = wifi_set_station_mode();
    if (ret != 0) {
        halt("Wi-Fi station mode configuration failed");
    }

    LOG_INF("Wi-Fi station mode configured");

    ret = wifi_connect_and_get_ip(ip, sizeof(ip));
    if (ret != 0) {
        halt("Wi-Fi connection/IP acquisition failed after retries");
    }

    LOG_INF("ESP8266 IP address: %s", ip);

    ret = tcp_server_start(TCP_PORT);
    if (ret != 0) {
        halt("TCP server start failed");
    }

    LOG_INF("TCP server started on port %u", TCP_PORT);

    k_thread_create(&sensor_t, sensor_stack,
                    K_THREAD_STACK_SIZEOF(sensor_stack),
                    sensor_thread, NULL, NULL, NULL,
                    5, 0, K_NO_WAIT);
    k_thread_name_set(&sensor_t, "sensor");

    k_thread_create(&display_t, display_stack,
                    K_THREAD_STACK_SIZEOF(display_stack),
                    display_thread, NULL, NULL, NULL,
                    6, 0, K_NO_WAIT);
    k_thread_name_set(&display_t, "display");

    k_thread_create(&command_t, command_stack,
                    K_THREAD_STACK_SIZEOF(command_stack),
                    command_thread, NULL, NULL, NULL,
                    4, 0, K_NO_WAIT);
    k_thread_name_set(&command_t, "command");

    k_thread_create(&network_t, network_stack,
                    K_THREAD_STACK_SIZEOF(network_stack),
                    network_thread, NULL, NULL, NULL,
                    3, 0, K_NO_WAIT);
    k_thread_name_set(&network_t, "network");

    LOG_INF("Connect laptop to %s:%u", ip, TCP_PORT);
    LOG_INF("Network monitoring application ready");

    return 0;
}
