#ifndef CUSTOM_GPIO_H

#define CUSTOM_GPIO_H

#include<stm32f4xx.h>

#include<stdint.h>

#define CUSTOM_GPIO_MODE_IT_RISING     0U
#define CUSTOM_GPIO_MODE_IT_FALLING    1U
#define CUSTOM_GPIO_MODE_IT_BOTH       2U

typedef enum
{
	CUSTOM_GPIO_MODE_INPUT=0,
	CUSTOM_GPIO_MODE_OUTPUT=1,
	CUSTOM_GPIO_MODE_AF=2,
	CUSTOM_GPIO_MODE_ANALOG=3
}gpio_mode_t;

typedef enum
{
	CUSTOM_GPIO_LOW=0,
	CUSTOM_GPIO_HIGH=1
}gpio_state_t;

typedef enum
{
    CUSTOM_GPIO_NO_PULL = 0,
    CUSTOM_GPIO_PULL_UP = 1,
    CUSTOM_GPIO_PULL_DOWN = 2

} gpio_pull_t;

int gpio_port_init(GPIO_TypeDef *port);

int gpio_set_mode(GPIO_TypeDef *port,uint8_t pin, gpio_mode_t mode);

int gpio_pull_config(GPIO_TypeDef *port,uint8_t pin,gpio_pull_t pull);

int gpio_write(GPIO_TypeDef *port,uint8_t pin,gpio_state_t state);

int gpio_read(GPIO_TypeDef *port,uint8_t pin);

int gpio_set_af(GPIO_TypeDef *port,uint8_t pin,uint8_t af);

int gpio_toggle(GPIO_TypeDef *port,uint8_t pin);

int gpio_interrupt_configure(GPIO_TypeDef *port,uint8_t pin,uint8_t trigger);

typedef void (*gpio_callback_t)(void);

int gpio_register_callback(uint8_t pin,gpio_callback_t callback);

int gpio_unregister_callback(uint8_t pin);

int gpio_interrupt_enable(uint8_t pin);

int gpio_interrupt_disable(uint8_t pin);

void gpio_interrupt_init(void);
#endif
