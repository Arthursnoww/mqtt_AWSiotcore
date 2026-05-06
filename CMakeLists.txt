# The following lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.5)

# Inclui os componentes essenciais (que agora você usa diretamente no main.c)
# cJSON é para o JSON.
# esp_driver_spi é para o SPI de hardware.
# esp_driver_gpio é para os pinos CE e CSN.
set(COMPONENTS "main cJSON esp_driver_spi esp_driver_gpio")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(nrf24_native_gateway)
