#include "app_led.h"
#include "led.h"
#include <stm32f4xx.h>
#include <errno.h>
#define LED13 (1U << 13U)
#define LED14 (1U << 14U)
int app_led_init(void)
{
    /* Reuse the supplied LED driver's PB13/PB14 initialization unchanged. */
    led_init();
    return 0;
}

int app_led_set(unsigned int led, bool on)
{
    uint32_t mask = (led==13U)?LED13:((led==14U)?LED14:0U);
    if (!mask) return -EINVAL;
    GPIOB->BSRR = on ? (mask<<16U) : mask; return 0;
}
int app_led_toggle(unsigned int led)
{
    uint32_t mask = (led==13U)?LED13:((led==14U)?LED14:0U);
    if (!mask) return -EINVAL;
    if (GPIOB->ODR & mask) GPIOB->BSRR=mask<<16U; else GPIOB->BSRR=mask;
    return 0;
}
void app_led_get(bool *led13, bool *led14)
{
    uint32_t odr=GPIOB->ODR;
    if (led13) *led13=(odr&LED13)==0U;
    if (led14) *led14=(odr&LED14)==0U;
}
