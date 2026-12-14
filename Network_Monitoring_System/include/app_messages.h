#ifndef APP_MESSAGES_H
#define APP_MESSAGES_H
#include <stdint.h>
#include <stdbool.h>
#include <zephyr/kernel.h>
typedef enum { DISPLAY_LED=1, DISPLAY_TEMP, DISPLAY_COMPLETE } display_mode_t;
typedef struct { display_mode_t mode; uint16_t adc_raw; int32_t temp_centi_c; bool led13; bool led14; } display_message_t;
typedef struct { uint32_t request_id; } sensor_request_t;
typedef struct { uint32_t request_id; int result; uint16_t adc_raw; int32_t temp_centi_c; } sensor_response_t;
#endif
