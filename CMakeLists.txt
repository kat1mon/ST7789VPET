cmake_minimum_required(VERSION 3.13)

set(PICO_SDK_PATH "./lib/pico_sdk")

include(${PICO_SDK_PATH}/pico_sdk_init.cmake)

project(FrontEnd C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
pico_sdk_init()

add_compile_options(-w)

add_executable(FrontEnd
	sprites.c
	FrontEnd.cpp
	BackEnd.cpp
	st7789_lcd.pio
)

pico_enable_stdio_usb(FrontEnd 1)
pico_enable_stdio_uart(FrontEnd 1)

pico_generate_pio_header(FrontEnd ${CMAKE_CURRENT_LIST_DIR}/st7789_lcd.pio)

target_link_libraries(FrontEnd
	pico_stdlib
	pico_multicore
	hardware_pio
	hardware_gpio
	hardware_interp
	hardware_pwm
	hardware_sync
)

pico_add_extra_outputs(FrontEnd)
