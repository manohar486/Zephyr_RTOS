#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/printk.h>

#define LED_NODE DT_ALIAS(led0)
#define BUTTON_NODE DT_ALIAS(sw0)

#if !DT_NODE_HAS_STATUS(LED_NODE, okay)
#error "LED alias led0 is not available"
#endif

#if !DT_NODE_HAS_STATUS(BUTTON_NODE, okay)
#error "Button alias sw0 is not available"
#endif

static const struct gpio_dt_spec led =
    GPIO_DT_SPEC_GET(LED_NODE, gpios);

static const struct gpio_dt_spec button =
    GPIO_DT_SPEC_GET(BUTTON_NODE, gpios);

static struct gpio_callback button_callback;

/* Work item */
static struct k_work button_work;

/* Work handler */
static void button_work_handler(struct k_work *work)
{
    gpio_pin_toggle_dt(&led);

    printk("Workqueue: Button processing completed\n");
}

/* GPIO interrupt callback */
static void button_isr(const struct device *dev,
                        struct gpio_callback *cb,
                        uint32_t pins)
{
    printk("ISR: Button interrupt occurred\n");

    k_work_submit(&button_work);
}

int main(void)
{
    int ret;

    printk("Workqueue Demo Started\n");

    /* Configure LED */
    if (!gpio_is_ready_dt(&led)) {
        printk("LED device not ready\n");
        return 0;
    }

    ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE);

    if (ret < 0) {
        printk("LED configuration failed\n");
        return 0;
    }

    /* Configure button */
    if (!gpio_is_ready_dt(&button)) {
        printk("Button device not ready\n");
        return 0;
    }

    ret = gpio_pin_configure_dt(&button, GPIO_INPUT);

    if (ret < 0) {
        printk("Button configuration failed\n");
        return 0;
    }

    /* Initialize work item */
    k_work_init(&button_work, button_work_handler);

    /* Initialize GPIO callback */
    gpio_init_callback(&button_callback,
                       button_isr,
                       BIT(button.pin));

    gpio_add_callback(button.port, &button_callback);

    /* Enable button interrupt */
    ret = gpio_pin_interrupt_configure_dt(
        &button,
        GPIO_INT_EDGE_TO_ACTIVE
    );

    if (ret < 0) {
        printk("Button interrupt configuration failed\n");
        return 0;
    }

    printk("Press the user button\n");

    while (1) {
        k_sleep(K_SECONDS(1));
    }

    return 0;
}
