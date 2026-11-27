#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#define STACK_SIZE 1024
#define THREAD_PRIORITY 5
#define MSGQ_SIZE 10


int count=0;

K_MSGQ_DEFINE(count_msgq, sizeof(int), MSGQ_SIZE, 4);

K_THREAD_STACK_DEFINE(incrementer_stack, STACK_SIZE);
K_THREAD_STACK_DEFINE(printer_stack, STACK_SIZE);

static struct k_thread incrementer_thread;
static struct k_thread printer_thread;

void incrementer_entry(void *p1, void *p2, void *p3)
{
   

    while (1) {
        count++;

        printk("Incrementer: count = %d\n", count);

        k_msgq_put(&count_msgq, &count, K_FOREVER);
        k_sleep(K_SECONDS(2));

	k_msgq_get(&count_msgq, &count, K_FOREVER);
       
       printk("Increamenter returnget  count :count =%d\n",count);
    }
}

void printer_entry(void *p1, void *p2, void *p3)
{
	int received_count;

	while (1) {
		k_msgq_get(&count_msgq, &received_count, K_FOREVER);

		printk("Printer: received count = %d\n", received_count);

		received_count--;

                printk("printer : received count decrement =%d\n",received_count);

		k_msgq_put(&count_msgq, &received_count, K_FOREVER);

		k_sleep(K_SECONDS(2));

	}
}

int main(void)
{
    count = 0;

    printk("Creating Two Threads with Message Queue\n");

    k_thread_create(
        &incrementer_thread,
        incrementer_stack,
        K_THREAD_STACK_SIZEOF(incrementer_stack),
        incrementer_entry,
        NULL,
        NULL,
        NULL,
        THREAD_PRIORITY,
        0,
        K_NO_WAIT
    );

    k_thread_create(
        &printer_thread,
        printer_stack,
        K_THREAD_STACK_SIZEOF(printer_stack),
        printer_entry,
        NULL,
        NULL,
        NULL,
        THREAD_PRIORITY,
        0,
        K_NO_WAIT
    );

    while (1) {
        printk("Main Thread Running\n");

        k_sleep(K_SECONDS(3));
    }

    return 0;
}

