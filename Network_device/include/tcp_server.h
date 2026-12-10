#ifndef TCP_SERVER_H
#define TCP_SERVER_H

#include <stdint.h>

/*
 * Starts the ESP8266 TCP server.
 * The ESP8266 must already be connected to Wi-Fi.
 */
int tcp_server_start(uint16_t port);

/*
 * Polls USART6 and parses ESP8266 notifications and +IPD payloads.
 * Call repeatedly from the application thread.
 */
void tcp_server_process(void);

#endif
