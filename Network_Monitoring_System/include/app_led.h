#ifndef APP_LED_H
#define APP_LED_H
#include <stdbool.h>
int app_led_init(void);
int app_led_set(unsigned int led, bool on);
int app_led_toggle(unsigned int led);
void app_led_get(bool *led13, bool *led14);
#endif
