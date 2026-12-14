#include "tcp_server.h"
#include "app_led.h"
#include "app_messages.h"

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <stdio.h>
#include <string.h>

LOG_MODULE_REGISTER(command_processor, LOG_LEVEL_INF);

extern struct k_msgq sensor_request_q;
extern struct k_msgq sensor_response_q;
extern struct k_msgq display_message_q;

static uint32_t next_request_id = 1U;

static int read_temperature(sensor_response_t *out)
{
    sensor_request_t request;
    int64_t deadline;

    if (out == NULL) {
        return -1;
    }

    request.request_id = next_request_id++;
    if (next_request_id == 0U) {
        next_request_id = 1U;
    }

    if (k_msgq_put(&sensor_request_q, &request, K_MSEC(100)) != 0) {
        return -1;
    }

    deadline = k_uptime_get() + 2000;

    for (;;) {
        sensor_response_t response;
        int64_t remaining = deadline - k_uptime_get();

        if (remaining <= 0) {
            return -2;
        }

        if (k_msgq_get(&sensor_response_q, &response,
                       K_MSEC((int32_t)remaining)) != 0) {
            return -2;
        }

        /* Ignore a stale response left by a previously timed-out request. */
        if (response.request_id == request.request_id) {
            *out = response;
            return response.result;
        }
    }
}

static void queue_display(display_mode_t mode,
                          uint16_t adc_raw,
                          int32_t temp_centi_c,
                          bool led13,
                          bool led14)
{
    display_message_t message = {
        .mode = mode,
        .adc_raw = adc_raw,
        .temp_centi_c = temp_centi_c,
        .led13 = led13,
        .led14 = led14
    };

    if (k_msgq_put(&display_message_q, &message, K_NO_WAIT) != 0) {
        display_message_t discarded;

        (void)k_msgq_get(&display_message_q, &discarded, K_NO_WAIT);
        (void)k_msgq_put(&display_message_q, &message, K_NO_WAIT);
    }
}

static void process_command(const tcp_command_t *command)
{
    char response[192];
    bool led13 = false;
    bool led14 = false;
    int ret = 0;
    display_mode_t display_mode = 0;
    sensor_response_t temperature = {0};
    const char *text;

    if (command == NULL) {
        return;
    }

    text = command->text;

    if (strcmp(text, "LED_ON_13") == 0) {
        ret = app_led_set(13U, true);
        (void)snprintf(response, sizeof(response),
                       ret ? "FAIL LED_ON_13\r\n"
                           : "SUCCESS LED_ON_13 PB13=ON\r\n");
    } else if (strcmp(text, "LED_OFF_13") == 0) {
        ret = app_led_set(13U, false);
        (void)snprintf(response, sizeof(response),
                       ret ? "FAIL LED_OFF_13\r\n"
                           : "SUCCESS LED_OFF_13 PB13=OFF\r\n");
    } else if (strcmp(text, "LED_ON_14") == 0) {
        ret = app_led_set(14U, true);
        (void)snprintf(response, sizeof(response),
                       ret ? "FAIL LED_ON_14\r\n"
                           : "SUCCESS LED_ON_14 PB14=ON\r\n");
    } else if (strcmp(text, "LED_OFF_14") == 0) {
        ret = app_led_set(14U, false);
        (void)snprintf(response, sizeof(response),
                       ret ? "FAIL LED_OFF_14\r\n"
                           : "SUCCESS LED_OFF_14 PB14=OFF\r\n");
    } else if ((strcmp(text, "LED_TOGGLE_13") == 0) ||
               (strcmp(text, "LED_TOGGLE_14") == 0)) {
        unsigned int pin = (strcmp(text, "LED_TOGGLE_13") == 0) ? 13U : 14U;

        ret = app_led_toggle(pin);
        app_led_get(&led13, &led14);

        bool state = (pin == 13U) ? led13 : led14;

        if (ret != 0) {
            (void)snprintf(response, sizeof(response),
                           "FAIL %s\r\n", text);
        } else {
            (void)snprintf(response, sizeof(response),
                           "SUCCESS %s PB%u=%s\r\n",
                           text, pin, state ? "ON" : "OFF");
        }
    } else if (strcmp(text, "LED_STATUS") == 0) {
        app_led_get(&led13, &led14);
        display_mode = DISPLAY_LED;

        (void)snprintf(response, sizeof(response),
                       "LED_STATUS PB13=%s PB14=%s\r\n",
                       led13 ? "ON" : "OFF",
                       led14 ? "ON" : "OFF");
    } else if ((strcmp(text, "GET_TEMP") == 0) ||
               (strcmp(text, "TEMP_STATUS") == 0)) {
        ret = read_temperature(&temperature);

        if (ret == 0) {
            (void)snprintf(response, sizeof(response),
                           "TEMP=%d.%02dC ADC=%u\r\n",
                           (int)(temperature.temp_centi_c / 100),
                           (int)(temperature.temp_centi_c % 100),
                           (unsigned int)temperature.adc_raw);

            if (strcmp(text, "TEMP_STATUS") == 0) {
                display_mode = DISPLAY_TEMP;
            }
        } else {
            (void)snprintf(response, sizeof(response),
                           "FAIL TEMP_READ error=%d\r\n", ret);
        }
    } else if (strcmp(text, "COMPLETE_STATUS") == 0) {
        app_led_get(&led13, &led14);
        ret = read_temperature(&temperature);

        if (ret == 0) {
            display_mode = DISPLAY_COMPLETE;
            (void)snprintf(response, sizeof(response),
                           "COMPLETE PB13=%s PB14=%s TEMP=%d.%02dC ADC=%u\r\n",
                           led13 ? "ON" : "OFF",
                           led14 ? "ON" : "OFF",
                           (int)(temperature.temp_centi_c / 100),
                           (int)(temperature.temp_centi_c % 100),
                           (unsigned int)temperature.adc_raw);
        } else {
            (void)snprintf(response, sizeof(response),
                           "FAIL COMPLETE_STATUS temp_error=%d\r\n", ret);
        }
    } else {
        ret = -1;
        (void)snprintf(response, sizeof(response),
                       "ERROR UNKNOWN_COMMAND %s\r\n", text);
    }

    if (display_mode != 0) {
        if (display_mode == DISPLAY_LED) {
            app_led_get(&led13, &led14);
        }

        queue_display(display_mode,
                      temperature.adc_raw,
                      temperature.temp_centi_c,
                      led13,
                      led14);
    }

    if (ret == 0) {
        LOG_INF("Command %s processed", text);
    } else {
        LOG_WRN("Command %s returned error %d", text, ret);
    }

    int tx_ret = tcp_server_send_response(command->link_id, response);
    if (tx_ret != 0) {
        LOG_ERR("TCP response failed: %d", tx_ret);
    }
}

void command_thread(void *a, void *b, void *c)
{
    ARG_UNUSED(a);
    ARG_UNUSED(b);
    ARG_UNUSED(c);

    for (;;) {
        tcp_command_t command;

        if (tcp_server_get_command(&command, K_FOREVER) == 0) {
            process_command(&command);
        }
    }
}
