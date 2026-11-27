#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/devicetree.h>
#include <zephyr/sys/printk.h>

#define LED0_NODE DT_ALIAS(led0)
#define LED1_NODE DT_ALIAS(led1)
#define LED2_NODE DT_ALIAS(led2)
#define LED3_NODE DT_ALIAS(led3)

static const struct gpio_dt_spec led0 =
    GPIO_DT_SPEC_GET(LED0_NODE, gpios);

static const struct gpio_dt_spec led1 =
    GPIO_DT_SPEC_GET(LED1_NODE, gpios);

static const struct gpio_dt_spec led2 =
    GPIO_DT_SPEC_GET(LED2_NODE, gpios);

static const struct gpio_dt_spec led3 =
    GPIO_DT_SPEC_GET(LED3_NODE, gpios);

#define SLEEP_TIME_MS 500

int main(void)
{
    int ret;

    const struct gpio_dt_spec *leds[] = {
        &led0,
        &led1,
        &led2,
        &led3
    };

    for (int i = 0; i < 4; i++)
    {
        if (!gpio_is_ready_dt(leds[i]))
        {
            printk("LED GPIO device is not ready\n");
            return 0;
        }

        ret = gpio_pin_configure_dt(
            leds[i],
            GPIO_OUTPUT_INACTIVE
        );

        if (ret < 0)
        {
            printk("LED configuration failed\n");
            return 0;
        }
    }

    printk("Zephyr LED application started\n");

    while (1)
    {
        for (int i = 0; i < 4; i++)
        {
            gpio_pin_set_dt(leds[i], 1);
            k_msleep(SLEEP_TIME_MS);

            gpio_pin_set_dt(leds[i], 0);
            k_msleep(SLEEP_TIME_MS);
        }
    }

    return 0;
}
