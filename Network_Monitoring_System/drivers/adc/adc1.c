#include <stm32f4xx.h>
#include <zephyr/kernel.h>
#include <errno.h>

#include "adc1.h"

#define ADC_MAX_VALUE       4095U
#define ADC_REFERENCE       3.3f

#define ADC1_CHANNEL_NUM 10U
/*
 * Function: adc1_gpio_init()
 *
 * Configure PC0 as analog input.
 * PC0 = ADC1_IN10
 */
static void adc1_gpio_init(void)
{
    /* Enable GPIOC clock */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;

    /* Read back to ensure clock enable */
    (void)RCC->AHB1ENR;

    /* Configure PC0 as analog mode: MODER0 = 11 */
    GPIOC->MODER &= ~(3U << (0U * 2U));
    GPIOC->MODER |=  (3U << (0U * 2U));

    /* Disable pull-up and pull-down */
    GPIOC->PUPDR &= ~(3U << (0U * 2U));
}


/*
 * Function: adc1_init()
 *
 * Enable ADC1 and configure channel 10.
 */
int adc1_init(void)
{
    /* Configure GPIO */
    adc1_gpio_init();

    /* Enable ADC1 clock */
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;

    (void)RCC->APB2ENR;

    /* Disable ADC before configuration */
    ADC1->CR2 &= ~ADC_CR2_ADON;

    /* Configure ADC prescaler: PCLK2 / 4 */
    ADC->CCR &= ~ADC_CCR_ADCPRE;
    ADC->CCR |= ADC_CCR_ADCPRE_0;

    /* 12-bit resolution */
    ADC1->CR1 &= ~ADC_CR1_RES;

    /* Single conversion, right alignment */
    ADC1->CR2 &= ~(ADC_CR2_CONT | ADC_CR2_ALIGN);

    /* Channel 10 sampling time = 480 cycles */
    ADC1->SMPR1 &= ~(7U << 0U);
    ADC1->SMPR1 |=  (7U << 0U);

    /* One conversion in regular sequence */
    ADC1->SQR1 &= ~ADC_SQR1_L;

    /* Select channel 10 as first conversion */
    ADC1->SQR3 &= ~ADC_SQR3_SQ1;
    ADC1->SQR3 |= (ADC1_CHANNEL_NUM << ADC_SQR3_SQ1_Pos);

    /* Enable ADC1 */
    ADC1->CR2 |= ADC_CR2_ADON;

    /* ADC stabilization delay */
    k_busy_wait(10);

    return 0;
}


/*
 * Function: adc1_read()
 *
 * Start conversion and read ADC result.
 */
int adc1_read(uint16_t *adc_value)
{
    if (adc_value == NULL)
    {
        return -EINVAL;
    }

    /* Clear previous EOC status if set */
    ADC1->SR &= ~ADC_SR_EOC;

    /* Start conversion */
    ADC1->CR2 |= ADC_CR2_SWSTART;

    /* Wait for conversion completion */
    uint32_t start_time = k_uptime_get_32();

    while (!(ADC1->SR & ADC_SR_EOC))
    {
        if ((uint32_t)(k_uptime_get_32() - start_time) > 10U)
        {
            return -ETIMEDOUT;
        }
    }

    /* Read conversion result */
    *adc_value = (uint16_t)ADC1->DR;

    return 0;
}


/*
 * Function: adc1_get_voltage()
 *
 * Convert raw ADC value into voltage.
 */
float adc1_get_voltage(uint16_t adc_value)
{
    return ((float)adc_value * ADC_REFERENCE) /
           ADC_MAX_VALUE;
}
