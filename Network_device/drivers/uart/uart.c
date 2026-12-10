#include<stm32f4xx.h>
#include<zephyr/kernel.h>
#include<stdio.h>
#include<errno.h>
#include "uart.h"
#include "gpio.h"


static int uart_clock_init(const USART_TypeDef *uart)
{
	switch((uintptr_t)uart)
	{
		case USART1_BASE:
			RCC->APB2ENR|=(1U<<4);
			break;
		case USART2_BASE:
			RCC->APB1ENR|=(1U<<17);
			break;
		case USART6_BASE:
			RCC->APB2ENR|=(1U<<5);
			break;
		default:
			return -EINVAL;
	}

	return 0;
}

static int uart_gpio_init(const uart_config_t *config)
{
	if(config==NULL)
		return -EINVAL;


	if(config->tx_pin > 15 || config->rx_pin > 15)
	{
		printf("Invalid pin\n");
		return -EINVAL;
	}

	if(config->tx_af > 15 || config->rx_af > 15)
	{
		printf("Invalid af pin\n");
		return -EINVAL;
	}

	int ret;

	ret=gpio_port_init(config->tx_port);

	if(ret < 0)
	{
		printf("tx Port init fails\n");
		return ret;
	}

	if(config->tx_port != config->rx_port)
	{

		ret=gpio_port_init(config->rx_port);
		if(ret < 0)
		{
			printf("tx Port init fails\n");
			return ret;
		}
	}


	gpio_set_mode(config->tx_port,config->tx_pin,CUSTOM_GPIO_MODE_AF);

	gpio_set_mode(config->rx_port,config->rx_pin,CUSTOM_GPIO_MODE_AF);

	gpio_set_af(config->tx_port,config->tx_pin,config->tx_af);

	gpio_set_af(config->rx_port,config->rx_pin,config->rx_af);

	return 0;
}


static int uart_set_baudrate(USART_TypeDef *uart,uint32_t baudrate)
{
	if(baudrate == 0)
	{
		printf("baudrate is invalid\n");
		return -EINVAL;
	}
	uint32_t brr;

	brr = ((uint64_t)UART_PCLK_FREQ + baudrate / 2U) / baudrate;

	uart->CR1 &=~USART_CR1_OVER8;

	uart->BRR=brr;
//	config->uart->CR1 |= (1U << 3);  // TE
//	config->uart->CR1 |= (1U << 2);  // RE
//	config->uart->CR1 |= (1U << 13); // UE

	return 0;

}

int uart_init(const uart_config_t *config)
{
    if (config == NULL)
        return -EINVAL;

    int ret;

    ret = uart_clock_init(config->uart);

    if (ret < 0)
        return ret;

    ret = uart_gpio_init(config);

    if (ret < 0)
        return ret;

    ret = uart_set_baudrate(config->uart, config->baudrate);

    if (ret < 0)
        return ret;

    config->uart->CR1 |= (1U << 3);
    config->uart->CR1 |= (1U << 2);
    config->uart->CR1 |= (1U << 13);

    return 0;
}
int uart_transmit(USART_TypeDef *uart,const uint8_t *data,size_t len)
{
	for(int i=0;i<len;i++)
	{
		while( !(uart->SR & (1<<7) ) );

		uart->DR=data[i];
	}

	while( !(uart->SR & (1U<<6) ));

	return 0;

}


int uart_receive(USART_TypeDef *uart,uint8_t *data,size_t len,uint32_t timeout_ms)
{

	int64_t start_time=k_uptime_get();

	for(int i=0;i<len;i++)
	{
		while( !(uart->SR & (1U<<5)))
		{
			if( (k_uptime_get() - start_time) >= timeout_ms)
			{
				if(i==0)
				{
					return -ETIMEDOUT;
				}

				return (int)i;
			}
		}

		data[i] =(uint8_t)uart->DR;
	}

	return (int)len;
}
