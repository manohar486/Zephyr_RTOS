#ifndef ADC1_H
#define ADC1_H

#include <stdint.h>

int adc1_init(void);
int adc1_read(uint16_t *adc_value);
float adc1_get_voltage(uint16_t adc_value);

#endif
