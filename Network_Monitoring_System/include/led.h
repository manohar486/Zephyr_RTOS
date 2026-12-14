#ifndef LED_H
#define LED_H

#include <stddef.h>

/* Initialize PB13 and PB14 as GPIO outputs. */
void led_init(void);

/* Execute LED commands received from TCP client. */
int led_process_command(const char *command,
                        char *response,
                        size_t response_size);

#endif

