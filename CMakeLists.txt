cmake_minimum_required(VERSION 3.16)

# JAVIT Robot Firmware for ESP32-S31-WROOM-1-N16R16V (1024x600 Landscape IPS)
# Requires ESP-IDF v6.1+ and esptool >= 5.3
set(EXTRA_COMPONENT_DIRS
    "${CMAKE_CURRENT_LIST_DIR}/components"
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(javit_esp32s31)
