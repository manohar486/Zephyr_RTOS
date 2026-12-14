#ifndef TCP_SERVER_H
#define TCP_SERVER_H
#include <stdint.h>
#include <stddef.h>
#include <zephyr/kernel.h>
#define TCP_COMMAND_MAX 96U
typedef struct { uint8_t link_id; char text[TCP_COMMAND_MAX]; } tcp_command_t;
int tcp_server_start(uint16_t port);
void tcp_server_process(void);
int tcp_server_get_command(tcp_command_t *command, k_timeout_t timeout);
int tcp_server_send_response(uint8_t link_id, const char *response);
#endif
