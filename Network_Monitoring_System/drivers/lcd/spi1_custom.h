#ifndef SPI1_CUSTOM_H
#define SPI1_CUSTOM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

int spi1_custom_init(void);
int spi1_custom_write(bool data_mode, const uint8_t *data, size_t length);
void spi1_custom_set_reset(bool high);

#endif
