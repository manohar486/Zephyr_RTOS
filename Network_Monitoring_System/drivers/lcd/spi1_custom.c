#include "spi1_custom.h"

#include <zephyr/kernel.h>
#include <errno.h>
#include <stdint.h>

#define REG32(addr) (*(volatile uint32_t *)(uintptr_t)(addr))
#define LCD_RCC_BASE       0x40023800UL
#define LCD_GPIOA_BASE     0x40020000UL
#define LCD_GPIOB_BASE     0x40020400UL
#define LCD_SPI1_BASE      0x40013000UL
#define LCD_RCC_AHB1ENR    REG32(LCD_RCC_BASE + 0x30U)
#define LCD_RCC_APB2ENR    REG32(LCD_RCC_BASE + 0x44U)
#define LCD_GPIOA_MODER    REG32(LCD_GPIOA_BASE + 0x00U)
#define LCD_GPIOA_OTYPER   REG32(LCD_GPIOA_BASE + 0x04U)
#define LCD_GPIOA_OSPEEDR  REG32(LCD_GPIOA_BASE + 0x08U)
#define LCD_GPIOA_PUPDR    REG32(LCD_GPIOA_BASE + 0x0CU)
#define LCD_GPIOA_AFRL     REG32(LCD_GPIOA_BASE + 0x20U)
#define LCD_GPIOA_BSRR     REG32(LCD_GPIOA_BASE + 0x18U)
#define LCD_GPIOB_MODER    REG32(LCD_GPIOB_BASE + 0x00U)
#define LCD_GPIOB_OTYPER   REG32(LCD_GPIOB_BASE + 0x04U)
#define LCD_GPIOB_OSPEEDR  REG32(LCD_GPIOB_BASE + 0x08U)
#define LCD_GPIOB_PUPDR    REG32(LCD_GPIOB_BASE + 0x0CU)
#define LCD_GPIOB_BSRR     REG32(LCD_GPIOB_BASE + 0x18U)
#define LCD_SPI1_CR1       REG32(LCD_SPI1_BASE + 0x00U)
#define LCD_SPI1_CR2       REG32(LCD_SPI1_BASE + 0x04U)
#define LCD_SPI1_SR        REG32(LCD_SPI1_BASE + 0x08U)
#define LCD_SPI1_DR        REG32(LCD_SPI1_BASE + 0x0CU)

#define LCD_SPI_SR_RXNE    (1U << 0U)
#define LCD_SPI_SR_TXE     (1U << 1U)
#define LCD_SPI_SR_BSY     (1U << 7U)
#define LCD_SPI_CR1_MSTR   (1U << 2U)
#define LCD_SPI_CR1_BR_DIV8 (2U << 3U)
#define LCD_SPI_CR1_SPE    (1U << 6U)
#define LCD_SPI_CR1_SSI    (1U << 8U)
#define LCD_SPI_CR1_SSM    (1U << 9U)
#define LCD_CS_PIN     4U  /* PA4 */
#define LCD_DC_PIN     0U  /* PB0 */
#define LCD_RESET_PIN  1U  /* PB1 */

static void gpioa_output(uint32_t pin)
{
    LCD_GPIOA_MODER = (LCD_GPIOA_MODER & ~(3U << (pin * 2U))) | (1U << (pin * 2U));
    LCD_GPIOA_OTYPER &= ~(1U << pin);
    LCD_GPIOA_OSPEEDR = (LCD_GPIOA_OSPEEDR & ~(3U << (pin * 2U))) | (2U << (pin * 2U));
    LCD_GPIOA_PUPDR &= ~(3U << (pin * 2U));
}

static void gpiob_output(uint32_t pin)
{
    LCD_GPIOB_MODER = (LCD_GPIOB_MODER & ~(3U << (pin * 2U))) | (1U << (pin * 2U));
    LCD_GPIOB_OTYPER &= ~(1U << pin);
    LCD_GPIOB_OSPEEDR = (LCD_GPIOB_OSPEEDR & ~(3U << (pin * 2U))) | (2U << (pin * 2U));
    LCD_GPIOB_PUPDR &= ~(3U << (pin * 2U));
}

static void lcd_cs(bool high) { LCD_GPIOA_BSRR = high ? (1U << LCD_CS_PIN) : (1U << (LCD_CS_PIN + 16U)); }
static void lcd_dc(bool data) { LCD_GPIOB_BSRR = data ? (1U << LCD_DC_PIN) : (1U << (LCD_DC_PIN + 16U)); }
void spi1_custom_set_reset(bool high) { LCD_GPIOB_BSRR = high ? (1U << LCD_RESET_PIN) : (1U << (LCD_RESET_PIN + 16U)); }

int spi1_custom_init(void)
{
    /* GPIOA + GPIOB clocks, then SPI1 clock. */
    LCD_RCC_AHB1ENR |= (1U << 0U) | (1U << 1U);
    LCD_RCC_APB2ENR |= (1U << 12U);
    (void)LCD_RCC_APB2ENR;

    /* PA4 CS output. PA5/6/7 SPI1 alternate function 5. */
    gpioa_output(LCD_CS_PIN);
    for (uint32_t pin = 5U; pin <= 7U; ++pin) {
        LCD_GPIOA_MODER = (LCD_GPIOA_MODER & ~(3U << (pin * 2U))) | (2U << (pin * 2U));
        LCD_GPIOA_OTYPER &= ~(1U << pin);
        LCD_GPIOA_OSPEEDR = (LCD_GPIOA_OSPEEDR & ~(3U << (pin * 2U))) | (2U << (pin * 2U));
        LCD_GPIOA_PUPDR &= ~(3U << (pin * 2U));
        LCD_GPIOA_AFRL = (LCD_GPIOA_AFRL & ~(0xFU << (pin * 4U))) | (5U << (pin * 4U));
    }

    /* PB0 = DC, PB1 = RESET. */
    gpiob_output(LCD_DC_PIN);
    gpiob_output(LCD_RESET_PIN);
    lcd_cs(true);
    lcd_dc(true);
    spi1_custom_set_reset(true);

    LCD_SPI1_CR1 = 0U;
    LCD_SPI1_CR2 = 0U;
    /* Master, software NSS, mode 0, 8-bit, MSB first, PCLK2/8. */
    LCD_SPI1_CR1 = LCD_SPI_CR1_MSTR | LCD_SPI_CR1_BR_DIV8 | LCD_SPI_CR1_SSM | LCD_SPI_CR1_SSI;
    LCD_SPI1_CR1 |= LCD_SPI_CR1_SPE;
    return 0;
}

static int spi1_transfer_byte(uint8_t value)
{
    uint32_t timeout = 1000000U;
    while ((LCD_SPI1_SR & LCD_SPI_SR_TXE) == 0U) {
        if (--timeout == 0U) return -ETIMEDOUT;
    }
    *(volatile uint8_t *)(uintptr_t)(LCD_SPI1_BASE + 0x0CU) = value;

    timeout = 1000000U;
    while ((LCD_SPI1_SR & LCD_SPI_SR_RXNE) == 0U) {
        if (--timeout == 0U) return -ETIMEDOUT;
    }
    (void)*(volatile uint8_t *)(uintptr_t)(LCD_SPI1_BASE + 0x0CU); /* Drain RX, including MISO. */
    return 0;
}

int spi1_custom_write(bool data_mode, const uint8_t *data, size_t length)
{
    if ((data == NULL) && (length != 0U)) return -EINVAL;
    lcd_dc(data_mode);
    lcd_cs(false);
    for (size_t i = 0U; i < length; ++i) {
        int ret = spi1_transfer_byte(data[i]);
        if (ret < 0) { lcd_cs(true); return ret; }
    }
    uint32_t timeout = 1000000U;
    while ((LCD_SPI1_SR & LCD_SPI_SR_BSY) != 0U) {
        if (--timeout == 0U) { lcd_cs(true); return -ETIMEDOUT; }
    }
    lcd_cs(true);
    return 0;
}
