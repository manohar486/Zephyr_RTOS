#ifndef WIFI_H
#define WIFI_H

#include <stdint.h>
#include <stddef.h>

#include "uart.h"

#define ESP_WIFI_UART       USART6
#define ESP_DEBUG_UART      USART1

#define ESP_RESPONSE_SIZE   512

int wifi_send_command(const char *command,
                      char *response,
                      size_t response_size,
                      uint32_t timeout_ms);

int wifi_set_station_mode(void);

int wifi_connect(const char *ssid,
                 const char *password);

int wifi_get_ip(char *ip_address,
                size_t ip_size);

#endif
