# Build, flash and hardware validation

This is the reviewed source revision. Keep the original uploaded ZIP as a rollback copy.

## 1. Extract and enter the project

```bash
unzip Network_Monitoring_System_Reviewed.zip
cd Network_Monitoring_System
```

Use the existing Zephyr virtual environment and workspace:

```bash
source ~/Downloads/Zephyr_RTOS/zephyrproject/.venv/bin/activate
export ZEPHYR_BASE="$HOME/Downloads/Zephyr_RTOS/zephyrproject/zephyr"
```

## 2. Confirm the baud rate before flashing

This revision preserves the configuration reported as working:

- USART1 PA9/PA10: 115200 8N1 (USB-TTL / Minicom).
- USART6 PC6/PC7: 115200 8N1 (ESP8266).
- ESP8266 AT firmware: 115200 8N1.

Do not send `AT+UART_DEF` as part of this test. Do not change either baud rate.

## 3. Build

From the project root:

```bash
west build -p always -b manu_f401/stm32f401xb
```

In the CMake output, verify that Zephyr reports it found `app.overlay`.

If your workspace sets a custom `DTC_OVERLAY_FILE` and the default overlay is not picked up, force this project's overlay:

```bash
west build -p always -b manu_f401/stm32f401xb -- -DDTC_OVERLAY_FILE="$PWD/app.overlay"
```

After configuration, verify the generated devicetree marks USART6 disabled:

```bash
grep -A8 -B2 'usart6' build/zephyr/zephyr.dts
```

USART6 is disabled as a Zephyr device because the custom UART driver owns its registers and IRQ. The custom driver still enables the USART6 hardware clock and configures PC6/PC7.

## 4. Flash and open Minicom

```bash
west flash
```

Open the USB-TTL console at 115200 8N1:

```bash
minicom -D /dev/ttyUSB0 -b 115200
```

The expected startup sequence is:

```text
STM32F401 network monitor starting
ESP8266 AT communication successful
Wi-Fi station mode configured
Wi-Fi connection attempt 1/3
ESP8266 IP address: <assigned IP>
[TCP] TCP server ready on port 8080
Network monitoring application ready
ADC1 ready: PC0 / channel 10 / LM35
```

Exact timestamps and ESP8266 event ordering will vary.

## 5. Test TCP from the laptop

From another terminal on the same Wi-Fi network:

```bash
gcc -Wall -Wextra -Werror -O2 host/tcp_client.c -o tcp_client
./tcp_client <ESP8266_IP> 8080
```

Test one command at a time:

```text
LED_ON_13
LED_OFF_13
LED_TOGGLE_13
LED_ON_14
LED_OFF_14
LED_TOGGLE_14
LED_STATUS
GET_TEMP
TEMP_STATUS
COMPLETE_STATUS
```

Verify physical PB13/PB14 LED states, LM35 values, LCD content and the TCP response.

## 6. What to report if anything fails

Please preserve and share:

1. The complete `west build` output, starting at CMake configuration.
2. The complete Minicom output from reset through the failure.
3. Whether `app.overlay` was reported as found.
4. The first failing TCP command and its client output.

Do not change the baud rate, board DTS, or custom driver files between the test and sharing the logs. That keeps the result reproducible.
