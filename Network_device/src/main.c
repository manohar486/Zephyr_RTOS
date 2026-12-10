#include <zephyr/kernel.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "uart.h"
#include "wifi.h"
#include "tcp_server.h"
#include "led.h"

/* Enter your Wi-Fi credentials locally. Do not publish the password. */
#define WIFI_SSID       "Ms"
#define WIFI_PASSWORD   "12345678"

#define TCP_SERVER_PORT 8080U

/* USART1: PC debug terminal, PA9 TX / PA10 RX, AF7. */
static const uart_config_t uart1_config = {
    .uart = USART1,
    .tx_port = GPIOA,
    .rx_port = GPIOA,
    .tx_pin = 9,
    .rx_pin = 10,
    .tx_af = 7,
    .rx_af = 7,
    .baudrate = 9600
};

/* USART6: ESP8266, PC6 TX / PC7 RX, AF8. */
static const uart_config_t uart6_config = {
    .uart = USART6,
    .tx_port = GPIOC,
    .rx_port = GPIOC,
    .tx_pin = 6,
    .rx_pin = 7,
    .tx_af = 8,
    .rx_af = 8,
    .baudrate = 9600
};

static void debug_print(const char *text)
{
    uart_transmit(USART1, (const uint8_t *)text, strlen(text));
}

static void fatal_error(const char *message)
{
    debug_print("\r\nFATAL: ");
    debug_print(message);
    debug_print("\r\nApplication halted.\r\n");

    while (1) {
        k_msleep(1000);
    }
}

int main(void)
{
    char response[ESP_RESPONSE_SIZE];
    char ip_address[32];
    int ret;

    if (uart_init(&uart1_config) < 0) {
        return -1;
    }

    debug_print("\r\n====================================\r\n");
    debug_print(" STM32F401 ESP8266 TCP SERVER\r\n");
    debug_print("====================================\r\n");

    if (uart_init(&uart6_config) < 0) {
        fatal_error("USART6 initialization failed");
    }

    debug_print("USART1 initialized\r\n");
    debug_print("USART6 initialized\r\n");

    led_init();

    debug_print("LED GPIO initialized\r\n");

    /* Allow ESP8266 to finish booting. */
    k_msleep(1500);

    ret = wifi_send_command("AT", response, sizeof(response), 3000U);
    if (ret != 0) {
        fatal_error("ESP8266 AT communication failed");
    }
    debug_print("ESP8266 communication successful\r\n");

    ret = wifi_set_station_mode();
    if (ret != 0) {
        fatal_error("Could not configure Wi-Fi station mode");
    }

    ret = wifi_connect(WIFI_SSID, WIFI_PASSWORD);
    if (ret != 0) {
        fatal_error("Wi-Fi connection failed; check local SSID/password");
    }

    ret = wifi_get_ip(ip_address, sizeof(ip_address));
    if (ret != 0) {
        fatal_error("Could not obtain ESP8266 IP address");
    }

    debug_print("\r\nESP8266 IP Address: ");
    debug_print(ip_address);
    debug_print("\r\n");

    ret = tcp_server_start(TCP_SERVER_PORT);
    if (ret != 0) {
        fatal_error("Could not start TCP server");
    }

    debug_print("\r\nWaiting for PC TCP client...\r\n");
    debug_print("Send newline-terminated text from the PC client.\r\n");

    while (1) {
        tcp_server_process();
        k_msleep(1);
    }

    return 0;
}
