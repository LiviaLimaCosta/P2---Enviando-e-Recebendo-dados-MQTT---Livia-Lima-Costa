# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0-a4)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0-a4)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()

set(PICO_BOARD pico2_w CACHE STRING "Board type")

include(pico_sdk_import.cmake)

project(mqtt_pico C CXX ASM)

pico_sdk_init()

add_executable(mqtt_pico mqtt_pico.cpp)

pico_set_program_name(mqtt_pico "mqtt_pico")
pico_set_program_version(mqtt_pico "0.1")

pico_enable_stdio_uart(mqtt_pico 0)
pico_enable_stdio_usb(mqtt_pico 1)

target_link_libraries(mqtt_pico
        pico_stdlib)

target_include_directories(mqtt_pico PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

target_link_libraries(mqtt_pico
        pico_cyw43_arch_none
        pico_lwip_mqtt
        pico_lwip_mbedtls
        pico_cyw43_arch_lwip_threadsafe_background
        tinyusb_board
        hardware_adc
)

pico_add_extra_outputs(mqtt_pico)
