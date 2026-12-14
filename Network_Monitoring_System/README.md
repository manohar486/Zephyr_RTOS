# Zephyr Network-Based Embedded Device Control & Monitoring System

Target: `manu_f401/stm32f401xb` (STM32F401RB), Zephyr 4.4.0.

## UART configuration — keep this configuration

| Peripheral | Pins | Connected device | Baud |
|---|---|---|---:|
| USART1 | PA9 TX / PA10 RX | USB-TTL / Minicom | 115200 8N1 |
| USART6 | PC6 TX / PC7 RX | ESP8266 | 115200 8N1 |

The ESP8266 AT firmware must be configured for **115200 8N1**. The application does not auto-detect or change its baud rate.

The board clock configuration used by this project is HSI 16 MHz, APB1 prescaler 1 and APB2 prescaler 1. USART1 and USART6 therefore use a 16 MHz peripheral clock. `uart.c` calculates BRR from the APB clock selected for each USART.

`app.overlay` disables Zephyr's USART6 device because the application owns USART6 directly through its custom register-level driver and RX interrupt. USART1 remains the Zephyr console/log UART.

## Hardware connections

| Function | MCU pin / peripheral |
|---|---|
| LED 1 | PB13, active-low |
| LED 2 | PB14, active-low |
| LM35 output | PC0 / ADC1_IN10 / ADC channel 10 |
| LCD CS | PA4 |
| LCD SCK | PA5 / SPI1_SCK |
| LCD MISO | PA6 / SPI1_MISO |
| LCD MOSI | PA7 / SPI1_MOSI |
| LCD DC | PB0 |
| LCD RESET | PB1 |
| USART1 TX/RX | PA9 / PA10 |
| USART6 TX/RX | PC6 / PC7 |

Ensure all devices share ground. The LM35 output must remain within the STM32 3.3 V ADC input range.

## UART receive architecture

USART6 reception is interrupt-driven:

1. USART6 RXNE/error interrupt reads the STM32 status register followed by the data register.
2. Received bytes are placed into a 2048-byte single-producer/single-consumer ring buffer.
3. `wifi_send_command()` consumes the ring during ESP8266 AT command exchanges.
4. After the TCP server starts, the TCP parser consumes the same ring.
5. The TCP server serializes its ring consumer with a Zephyr mutex. The USART6 ISR never calls Zephyr kernel APIs.

This avoids competing polling and interrupt readers of USART6. Hardware overrun, framing, noise, parity and software ring-drop counters are available for diagnostics.

## Wi-Fi and TCP

SSID and password are defined in `src/main.c`:

```c
#define WIFI_SSID     "Ms"
#define WIFI_PASSWORD "12345678"
```

The ESP8266 runs in station mode and exposes a TCP server on port 8080. The application retries Wi-Fi association and IP acquisition up to three times.

The laptop connects to the IP printed by the STM32:

```bash
gcc -Wall -Wextra -O2 host/tcp_client.c -o tcp_client
./tcp_client <ESP8266_IP> 8080
```

The host client handles partial TCP writes and reads the response through its newline terminator.

## Supported commands

| Command | Action |
|---|---|
| `LED_ON_13` | Turn PB13 LED on |
| `LED_OFF_13` | Turn PB13 LED off |
| `LED_TOGGLE_13` | Toggle PB13 LED |
| `LED_ON_14` | Turn PB14 LED on |
| `LED_OFF_14` | Turn PB14 LED off |
| `LED_TOGGLE_14` | Toggle PB14 LED |
| `LED_STATUS` | Return both LED states and update LCD |
| `GET_TEMP` | Read LM35 and return ADC/temperature |
| `TEMP_STATUS` | Read LM35, return result and update LCD |
| `COMPLETE_STATUS` | Return both LEDs and LM35 status; update LCD |

Commands are newline-terminated. The host client appends the newline when Enter is pressed.

## LM35 conversion

LM35 sensitivity is 10 mV/°C. With a 3.3 V ADC reference and 12-bit conversion:

```text
temperature_centi_C = (adc_raw * 33000 + 2047) / 4095
```

This assumes the ADC reference is 3.3 V. Actual accuracy depends on the board's analog supply/reference, sensor tolerance, wiring and calibration.

## Build and flash

Run from the Zephyr workspace where the custom `manu_f401` board is registered:

```bash
source .venv/bin/activate
export ZEPHYR_BASE="$HOME/Downloads/Zephyr_RTOS/zephyrproject/zephyr"
west build -p always -b manu_f401/stm32f401xb -s /path/to/Network_Monitoring_System
west flash -d /path/to/Network_Monitoring_System/build
```

The project includes `app.overlay`. During configuration, verify the build log reports that this overlay was found and applied. It disables the Zephyr USART6 device while retaining USART1 as the console.

## Important validation note

The source package has been statically reviewed and corrected, but it has **not** been built in the user's Zephyr workspace or tested on the physical STM32/ESP8266/LCD/LM35 hardware in this environment. Hardware success depends on the ESP8266 actually being set to 115200 8N1, the listed pin wiring, the supplied custom board/clock configuration and the AT firmware supporting `AT+CIPMUX`, `AT+CIPSERVER` and `AT+CIPSEND`.
