#include<stm32f4xx.h>
#include "gpio.h"
#include<stdint.h>
#include<errno.h>
#include <zephyr/irq.h>

static gpio_callback_t gpio_callbacks[16] = {NULL};

int gpio_port_init(GPIO_TypeDef *port)
{
	switch((uintptr_t)port)
	{
		case GPIOA_BASE : RCC->AHB1ENR |=(1U<<0); break;
		case GPIOB_BASE : RCC->AHB1ENR |=(1U<<1); break;
		case GPIOC_BASE : RCC->AHB1ENR |=(1U<<2); break;
		default    :  return -EINVAL;
	}
	return 0;
}

int gpio_set_mode(GPIO_TypeDef *port,uint8_t pin,gpio_mode_t mode)
{
	if(pin > 15 || (unsigned int)mode > 3)
	{
		return -EINVAL;
	}

	int ret;
	ret=gpio_port_init(port);

	if(ret < 0)
	{
		return ret;
	}

	port->MODER &=~(3U <<(pin * 2));
	
	port->MODER |= ((uint32_t)mode<<(pin * 2));

	return 0;
}

int gpio_pull_config(GPIO_TypeDef *port,uint8_t pin,gpio_pull_t pull)
{
    int ret;

    if (pin > 15 || (uint32_t)pull > 2U)
    {
        return -EINVAL;
    }

    ret = gpio_port_init(port);

    if (ret < 0)
    {
        return ret;
    }

    /* Clear existing pull configuration */
    port->PUPDR &= ~(3U << (pin * 2U));

    /* Set required pull configuration */
    port->PUPDR |= ((uint32_t)pull << (pin * 2U));

    return 0;
}

int gpio_write(GPIO_TypeDef *port,uint8_t pin,gpio_state_t state)
{
	int ret;

	if(pin > 15 || (uint32_t) state > 1)
	{
		return -EINVAL;
	}

	ret=gpio_port_init(port);

	if(ret < 0)
	{
		return ret;
	}

	if(state==CUSTOM_GPIO_HIGH)
	{
		port->ODR|=(1U<<pin);
	}
	else
	{
		port->ODR&=~(1<<pin);
	}
	return 0;
}

int gpio_read(GPIO_TypeDef *port,uint8_t pin)
{
	int ret;
	
	if(pin >15)
	{
		return -EINVAL;
	}

	ret=gpio_port_init(port);

	if(ret < 0)
	{
		return ret;
	}

	return ((port->IDR >> pin) & 1);
}

int gpio_set_af(GPIO_TypeDef *port,uint8_t pin,uint8_t af)
{
	uint32_t index,shift;
	int ret;

	if(port == NULL || pin > 15U || af > 15U)
	{
		return -EINVAL;
	}

	ret = gpio_port_init(port);
	if(ret < 0)
	{
		return ret;
	}

	index=pin/8U;
	shift=(pin % 8U)*4U;

	port->AFR[index] &= ~(0xFU << shift);
	port->AFR[index] |= ((uint32_t)af << shift);

	return 0;
}

int gpio_toggle(GPIO_TypeDef *port, uint8_t pin)
{
    int ret;

    if (pin > 15)
    {
        return -EINVAL;
    }

    ret = gpio_port_init(port);

    if (ret < 0)
    {
        return ret;
    }

    port->ODR ^= (1U << pin);

    return 0;
}


int gpio_interrupt_configure(GPIO_TypeDef *port,uint8_t pin,uint8_t trigger)
{
	if(pin > 15 || trigger > CUSTOM_GPIO_MODE_IT_BOTH)
		return -EINVAL;

	uint8_t index,shift,port_mode;

	if(port==GPIOA)
		port_mode=0;
	else if(port==GPIOB)
		port_mode=1;
	else if(port==GPIOC)
		port_mode=2;
	else
		return -EINVAL;

	RCC->APB2ENR |=(1U<<14);
	EXTI->IMR &= ~(1U << pin);

	index=pin/4;
	shift=(pin%4)*4;

	SYSCFG->EXTICR[index]&=~(0xF << shift);
	SYSCFG->EXTICR[index]|=((uint32_t)port_mode << shift);

	EXTI->RTSR &= ~(1U << pin);
	EXTI->FTSR &= ~(1U << pin);

	switch(trigger)
	{
		case CUSTOM_GPIO_MODE_IT_RISING:
			EXTI->RTSR |= (1U << pin);
			break;
		case CUSTOM_GPIO_MODE_IT_FALLING:
			EXTI->FTSR |= (1U << pin);
			break;
		case CUSTOM_GPIO_MODE_IT_BOTH:
			EXTI->RTSR |= (1U << pin);
			EXTI->FTSR |= (1U << pin);
			break;
	}

	EXTI->PR = (1U<<pin);
	return 0;
}

static void gpio_isr(const void *arg)
{
   uint32_t mask = (uint32_t)(uintptr_t)arg;

    uint32_t pending = EXTI->PR & EXTI->IMR & mask;

    for (uint8_t pin = 0; pin < 16; pin++)
    {
        if (pending & (1U << pin))
        {
            EXTI->PR = (1U << pin);

            if (gpio_callbacks[pin] != NULL)
            {
                gpio_callbacks[pin]();
            }
        }
    }
}

static int gpio_get_irq(uint8_t pin)
{
    if (pin > 15)
        return -EINVAL;

    if (pin <= 4)
        return EXTI0_IRQn + pin;

    else if (pin <= 9)
        return EXTI9_5_IRQn;

    else
        return EXTI15_10_IRQn;
}

int gpio_interrupt_enable(uint8_t pin)
{
    int irq = gpio_get_irq(pin);

    if (irq < 0)
        return irq;

    EXTI->PR = (1U << pin);

    EXTI->IMR |= (1U << pin);

    irq_enable(irq);

    return 0;
}

int gpio_register_callback(uint8_t pin,
                           gpio_callback_t callback)
{
    if (pin > 15 || callback == NULL)
        return -EINVAL;

    unsigned int key = irq_lock();

    gpio_callbacks[pin] = callback;

    irq_unlock(key);

    return 0;
}

int gpio_unregister_callback(uint8_t pin)
{
    if (pin > 15)
        return -EINVAL;

    unsigned int key = irq_lock();

    gpio_callbacks[pin] = NULL;

    irq_unlock(key);

    return 0;
}


void gpio_interrupt_init(void)
{
    IRQ_CONNECT(EXTI0_IRQn, 2,
                gpio_isr, (void *)0x0001U, 0);

    IRQ_CONNECT(EXTI1_IRQn, 2,
                gpio_isr, (void *)0x0002U, 0);

    IRQ_CONNECT(EXTI2_IRQn, 2,
                gpio_isr, (void *)0x0004U, 0);

    IRQ_CONNECT(EXTI3_IRQn, 2,
                gpio_isr, (void *)0x0008U, 0);

    IRQ_CONNECT(EXTI4_IRQn, 2,
                gpio_isr, (void *)0x0010U, 0);

    IRQ_CONNECT(EXTI9_5_IRQn, 2,
                gpio_isr, (void *)0x03E0U, 0);

    IRQ_CONNECT(EXTI15_10_IRQn, 2,
                gpio_isr, (void *)0xFC00U, 0);
}

int gpio_interrupt_disable(uint8_t pin)
{
    if (pin > 15)
        return -EINVAL;

    EXTI->IMR &= ~(1U << pin);

    EXTI->PR = (1U << pin);

    return 0;
}
