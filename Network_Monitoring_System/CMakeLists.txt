cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(Zephyr_Network_Monitoring_System)
target_include_directories(app PRIVATE include drivers/adc drivers/lcd)
target_sources(app PRIVATE
    src/main.c
    src/command_processor.c
    src/sensor_manager.c
    src/display_ui.c
    drivers/gpio/gpio.c
    drivers/led/led.c
    drivers/led/app_led.c
    drivers/uart/uart.c
    drivers/wifi/wifi.c
    drivers/tcp_server/tcp_server.c
    drivers/adc/adc1.c
    drivers/lcd/spi1_custom.c
    drivers/lcd/ili9341.c
)
