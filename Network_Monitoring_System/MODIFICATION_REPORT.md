# Project review and modification report

Reviewed from the uploaded Network_Monitoring_System.zip and the separately supplied manu_f401.dts.

## Preserved runtime configuration

- USART1 PA9/PA10: 115200 8N1 (USB-TTL / Minicom).
- USART6 PC6/PC7: 115200 8N1 (ESP8266).
- HSI / APB1 / APB2: 16 MHz / 16 MHz / 16 MHz as described by the supplied board DTS.
- ESP8266 SSID: Ms.
- TCP port: 8080.
- LEDs: PB13/PB14, active-low.
- LM35: PC0 / ADC1 channel 10.
- LCD: ILI9341 over SPI1.

## Files modified

1. `drivers/uart/uart.c`
   - Added USART6 RX interrupt and 2048-byte ring buffer.
   - Added SR-then-DR error clearing and counters for ORE/FE/NE/PE/ring drops.
   - Added non-blocking ring read, flush and stats APIs.
   - Validated GPIO setup return values.
   - Configures 8N1, oversampling x16 and APB-specific BRR.
   - Added bounded transmit timeout.

2. `include/uart.h`
   - Added APB1/APB2 clock definitions, RX stats structure and ring-buffer APIs.

3. `drivers/wifi/wifi.c`
   - Removed direct polling reads of USART6 SR/DR.
   - Uses the UART driver's RX ring.
   - Collects complete AT responses through OK/error/timeout handling.
   - Reports hardware overrun and ring-drop counter changes.
   - Retains AT+CIFSR station-IP extraction.

4. `drivers/tcp_server/tcp_server.c`
   - Removed its separate USART6 ISR/ring buffer.
   - Uses the same UART-driver RX ring as Wi-Fi.
   - Serializes ring consumption with a mutex.
   - Parses +IPD payloads and splits newline-separated commands.
   - Preserves incoming +IPD data while waiting for CIPSEND prompt/SEND OK.
   - Handles payload overflow and command-queue-full cases.

5. `src/main.c`
   - Preserved both USARTs at 115200.
   - Corrected misleading comments.
   - Added up to three Wi-Fi association/IP acquisition attempts.

6. `app.overlay` (new)
   - Keeps USART1 at 115200 and disables the Zephyr USART6 device so the custom driver owns USART6 and its IRQ.

7. `drivers/adc/adc1.c`
   - Uses numeric ADC channel index 10 in SQR3 instead of the HAL `ADC_CHANNEL_10` encoded macro. This is a functional correction for ADC channel selection.

8. `drivers/gpio/gpio.c`
   - Removed unused variable warning and validates the GPIO port before AF register access.

9. `drivers/lcd/spi1_custom.c`
   - Renamed private raw-register macros with an LCD prefix to avoid CMSIS macro redefinition warnings. Register values and transfer behaviour are unchanged.

10. `drivers/lcd/ili9341.c`
    - Increased formatted text buffer from 24 to 32 bytes to prevent temperature-string truncation.

11. `src/display_ui.c`
    - Expanded misleading one-line conditionals, added text/coordinate bounds checks and retained the same screen content.

12. `src/command_processor.c`
    - Matches sensor responses to request IDs, avoids consuming stale responses and clarifies command dispatch/response generation.

13. `src/sensor_manager.c`
    - Does not repeatedly access ADC hardware after ADC initialization failure; returns `-ENODEV` to requests.

14. `drivers/led/led.c`
    - Corrected PB13/PB14 comments, response labels and the `LED_TOGGLE_14` command typo.

15. `host/tcp_client.c`
    - Handles partial TCP sends and receives until a complete newline-terminated response is available.

16. `README.md`
    - Updated baud-rate, receive architecture, build and hardware validation documentation.

## Warnings addressed from the supplied build log

- `gpio.c`: unused `ret`.
- `display_ui.c`: misleading indentation.
- `tcp_server.c`: misleading indentation.
- `spi1_custom.c`: duplicate CMSIS macro definitions.
- `ili9341.c`: possible `snprintf` truncation.
- ADC channel macro warning from the earlier build was addressed by using the uniquely named numeric `ADC1_CHANNEL_NUM`; the current uploaded ZIP had already renamed the local macro but still used the HAL macro at the SQR3 assignment.

## Validation status

This environment did not contain the user's Zephyr 4.4.0 workspace, custom board build tree or Zephyr SDK installation. Therefore no claim is made that this revision has passed `west build` or physical hardware testing here. The user must build and test it in the supplied workspace before flashing.
