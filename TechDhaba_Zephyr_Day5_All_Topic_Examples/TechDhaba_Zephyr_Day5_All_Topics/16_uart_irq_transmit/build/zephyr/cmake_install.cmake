# Install script for directory: /home/mirafra/Downloads/Zephyr_RTOS/zephyrproject/zephyr

# Set the install prefix
if(NOT DEFINED CMAKE_INSTALL_PREFIX)
  set(CMAKE_INSTALL_PREFIX "/usr/local")
endif()
string(REGEX REPLACE "/$" "" CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}")

# Set the install configuration name.
if(NOT DEFINED CMAKE_INSTALL_CONFIG_NAME)
  if(BUILD_TYPE)
    string(REGEX REPLACE "^[^A-Za-z0-9_]+" ""
           CMAKE_INSTALL_CONFIG_NAME "${BUILD_TYPE}")
  else()
    set(CMAKE_INSTALL_CONFIG_NAME "")
  endif()
  message(STATUS "Install configuration: \"${CMAKE_INSTALL_CONFIG_NAME}\"")
endif()

# Set the component getting installed.
if(NOT CMAKE_INSTALL_COMPONENT)
  if(COMPONENT)
    message(STATUS "Install component: \"${COMPONENT}\"")
    set(CMAKE_INSTALL_COMPONENT "${COMPONENT}")
  else()
    set(CMAKE_INSTALL_COMPONENT)
  endif()
endif()

# Is this installation the result of a crosscompile?
if(NOT DEFINED CMAKE_CROSSCOMPILING)
  set(CMAKE_CROSSCOMPILING "TRUE")
endif()

# Set default install directory permissions.
if(NOT DEFINED CMAKE_OBJDUMP)
  set(CMAKE_OBJDUMP "/home/mirafra/zephyr-sdk-1.0.1/gnu/x86_64-zephyr-elf/bin/x86_64-zephyr-elf-objdump")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/zephyr/arch/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/zephyr/lib/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/zephyr/soc/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/zephyr/boards/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/zephyr/subsys/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/zephyr/drivers/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/acpica/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/cmsis/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/cmsis-dsp/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/cmsis-nn/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/cmsis_6/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/dhara/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/fatfs/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/adi/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/hal_afbr/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/hal_ambiq/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/atmel/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/hal_bouffalolab/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/hal_espressif/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/hal_ethos_u/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/hal_gigadevice/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/hal_infineon/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/hal_intel/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/microchip/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/hal_nordic/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/nuvoton/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/hal_nxp/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/openisa/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/quicklogic/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/hal_realtek/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/hal_renesas/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/hal_rpi_pico/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/hal_sifli/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/hal_silabs/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/hal_st/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/hal_stm32/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/hal_tdk/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/hal_telink/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/ti/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/hal_wch/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/hal_wurthelektronik/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/xtensa/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/hostap/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/liblc3/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/libmctp/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/libmetal/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/libsbc/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/littlefs/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/lora-basics-modem/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/loramac-node/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/lvgl/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/mbedtls/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/mcuboot/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/mipi-sys-t/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/nanopb/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/nrf_wifi/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/open-amp/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/openthread/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/percepio/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/picolibc/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/segger/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/trusted-firmware-a/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/trusted-firmware-m/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/uoscore-uedhoc/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/zcbor/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/modules/nrf_hw_models/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/zephyr/kernel/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/zephyr/cmake/flash/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/zephyr/cmake/usage/cmake_install.cmake")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  # Include the install script for the subdirectory.
  include("/home/mirafra/Downloads/Zephyr_RTOS/TechDhaba_Zephyr_Day5_All_Topic_Examples/TechDhaba_Zephyr_Day5_All_Topics/16_uart_irq_transmit/build/zephyr/cmake/reports/cmake_install.cmake")
endif()

