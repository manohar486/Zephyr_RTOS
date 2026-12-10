#include "led.h"
#include "uart.h"

#include <stdio.h>
#include <string.h>
#include <stdint.h>

/* LED pin definitions */
#define LED1_PIN    13U
#define LED2_PIN    14U

#define LED1_MASK   (1U << LED1_PIN)
#define LED2_MASK   (1U << LED2_PIN)

/* Initialize GPIOB pins PB12 and PB13 */
void led_init(void)
{
    /* Enable GPIOB peripheral clock */
    RCC->AHB1ENR |= (1U << 1);

    /* Ensure clock enable has taken effect */
    (void)RCC->AHB1ENR;

    /* Configure PB12 as output */
    GPIOB->MODER &= ~(3U << (LED1_PIN * 2U));
    GPIOB->MODER |=  (1U << (LED1_PIN * 2U));

    /* Configure PB13 as output */
    GPIOB->MODER &= ~(3U << (LED2_PIN * 2U));
    GPIOB->MODER |=  (1U << (LED2_PIN * 2U));

    /* Push-pull output */
    GPIOB->OTYPER &= ~(LED1_MASK | LED2_MASK);

    /* Low speed */
    GPIOB->OSPEEDR &= ~((3U << (LED1_PIN * 2U)) |
                        (3U << (LED2_PIN * 2U)));

    /* No pull-up or pull-down */
    GPIOB->PUPDR &= ~((3U << (LED1_PIN * 2U)) |
                      (3U << (LED2_PIN * 2U)));

    /* Initially turn both LEDs OFF */
    GPIOB->BSRR = (LED1_MASK | LED2_MASK);
}

/* Execute commands and prepare response for Minicom */
int led_process_command(const char *command,
                        char *response,
                        size_t response_size)
{
    if (command == NULL || response == NULL || response_size == 0U) {
        return -1;
    }

    response[0] = '\0';

    /* LED 1: PB13 */
    if (strcmp(command, "LED_ON_13") == 0) {

        GPIOB->BSRR = LED1_MASK<<16U;

        snprintf(response, response_size,
                 "LED PB12 turned ON\r\n");

    } else if (strcmp(command, "LED_OFF_13") == 0) {

        GPIOB->BSRR = LED1_MASK;

        snprintf(response, response_size,
                 "LED PB12 turned OFF\r\n");

    } else if (strcmp(command, "LED_TOGGLE_13") == 0) {

        GPIOB->ODR ^= LED1_MASK;

        snprintf(response, response_size,
                 "LED PB12 toggled\r\n");

    }

    /* LED 2: PB14 */
    else if (strcmp(command, "LED_ON_14") == 0) {

        GPIOB->BSRR = LED2_MASK<<16U;

        snprintf(response, response_size,
                 "LED PB13 turned ON\r\n");

    } else if (strcmp(command, "LED_OFF_14") == 0) {

        GPIOB->BSRR = LED2_MASK;

        snprintf(response, response_size,
                 "LED PB13 turned OFF\r\n");

    } else if (strcmp(command, "LED_TOGGLE_13") == 0) {

        GPIOB->ODR ^= LED2_MASK;

        snprintf(response, response_size,
                 "LED PB13 toggled\r\n");

    }

    /* Report current LED states */
    else if (strcmp(command, "LED_STATUS") == 0) {

        snprintf(response, response_size,
                 "LED PB13: %s\r\nLED PB14: %s\r\n",
                 (GPIOB->ODR & LED1_MASK) ? "OFF" : "ON",
                 (GPIOB->ODR & LED2_MASK) ? "OFF" : "ON");

    } else {

        snprintf(response, response_size,
                 "Unknown command: %s\r\n", command);

        return -1;
    }

    return 0;
}
