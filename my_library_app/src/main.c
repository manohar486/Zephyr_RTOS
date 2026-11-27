#include <zephyr/kernel.h>
#include <mylibrary.h>

int main(void)
{
    int result;

    result = add_numbers(10, 20);

    printk("Result = %d\n", result);

    return 0;
}
