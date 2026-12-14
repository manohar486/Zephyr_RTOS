#include "adc1.h"
#include "app_messages.h"

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <errno.h>
#include <stdint.h>

LOG_MODULE_REGISTER(sensor_manager, LOG_LEVEL_INF);

extern struct k_msgq sensor_request_q;
extern struct k_msgq sensor_response_q;

void sensor_thread(void *a, void *b, void *c)
{
    bool adc_ready;

    ARG_UNUSED(a);
    ARG_UNUSED(b);
    ARG_UNUSED(c);

    adc_ready = (adc1_init() == 0);
    if (adc_ready) {
        LOG_INF("ADC1 ready: PC0 / channel 10 / LM35");
    } else {
        LOG_ERR("ADC1 initialization failed (PC0/CH10)");
    }

    for (;;) {
        sensor_request_t request;
        sensor_response_t response = {0};

        if (k_msgq_get(&sensor_request_q, &request, K_FOREVER) != 0) {
            continue;
        }

        response.request_id = request.request_id;

        if (!adc_ready) {
            response.result = -ENODEV;
        } else {
            response.result = adc1_read(&response.adc_raw);
        }

        if (response.result == 0) {
            /*
             * LM35 sensitivity: 10 mV/°C.
             * With 3.3 V reference and 12-bit ADC:
             * centi-degrees C = ADC * 33000 / 4095.
             */
            response.temp_centi_c =
                (int32_t)(((uint32_t)response.adc_raw * 33000U + 2047U)
                          / 4095U);

            LOG_INF("ADC raw=%u temperature=%d.%02d C",
                    response.adc_raw,
                    (int)(response.temp_centi_c / 100),
                    (int)(response.temp_centi_c % 100));
        } else {
            LOG_ERR("ADC read failed: %d", response.result);
        }

        (void)k_msgq_put(&sensor_response_q, &response, K_FOREVER);
    }
}
