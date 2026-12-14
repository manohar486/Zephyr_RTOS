#include "led.h"

#include <stm32f4xx.h>

#include <stdio.h>
#include <string.h>
#include <stdint.h>

#define LED1_PIN    13U
#define LED2_PIN    14U
#define LED1_MASK   (1U << LED1_PIN)
#define LED2_MASK   (1U << LED2_PIN)

/* PB13 and PB14 LEDs are active-low. */
void led_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    (void)RCC->AHB1ENR;

    GPIOB->MODER &= ~((3U << (LED1_PIN * 2U)) |
                      (3U << (LED2_PIN * 2U)));
    GPIOB->MODER |=  ((1U << (LED1_PIN * 2U)) |
                      (1U << (LED2_PIN * 2U)));

    GPIOB->OTYPER &= ~(LED1_MASK | LED2_MASK);
    GPIOB->OSPEEDR &= ~((3U << (LED1_PIN * 2U)) |
                        (3U << (LED2_PIN * 2U)));
    GPIOB->PUPDR &= ~((3U << (LED1_PIN * 2U)) |
                      (3U << (LED2_PIN * 2U)));

    /* Active-low: drive high to switch both LEDs OFF. */
    GPIOB->BSRR = LED1_MASK | LED2_MASK;
}

int led_process_command(const char *command,
                        char *response,
                        size_t response_size)
{
    if ((command == NULL) || (response == NULL) ||
        (response_size == 0U)) {
        return -1;
    }

    response[0] = '\0';

    if (strcmp(command, "LED_ON_13") == 0) {
        GPIOB->BSRR = LED1_MASK << 16U;
        (void)snprintf(response, response_size, "LED PB13 turned ON\r\n");
    } else if (strcmp(command, "LED_OFF_13") == 0) {
        GPIOB->BSRR = LED1_MASK;
        (void)snprintf(response, response_size, "LED PB13 turned OFF\r\n");
    } else if (strcmp(command, "LED_TOGGLE_13") == 0) {
        GPIOB->ODR ^= LED1_MASK;
        (void)snprintf(response, response_size, "LED PB13 toggled\r\n");
    } else if (strcmp(command, "LED_ON_14") == 0) {
        GPIOB->BSRR = LED2_MASK << 16U;
        (void)snprintf(response, response_size, "LED PB14 turned ON\r\n");
    } else if (strcmp(command, "LED_OFF_14") == 0) {
        GPIOB->BSRR = LED2_MASK;
        (void)snprintf(response, response_size, "LED PB14 turned OFF\r\n");
    } else if (strcmp(command, "LED_TOGGLE_14") == 0) {
        GPIOB->ODR ^= LED2_MASK;
        (void)snprintf(response, response_size, "LED PB14 toggled\r\n");
    } else if (strcmp(command, "LED_STATUS") == 0) {
        (void)snprintf(response, response_size,
                       "LED PB13: %s\r\nLED PB14: %s\r\n",
                       (GPIOB->ODR & LED1_MASK) ? "OFF" : "ON",
                       (GPIOB->ODR & LED2_MASK) ? "OFF" : "ON");
    } else {
        (void)snprintf(response, response_size,
                       "Unknown command: %s\r\n", command);
        return -1;
    }

    return 0;
}
