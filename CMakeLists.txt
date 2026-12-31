cmake_minimum_required(VERSION 3.13)

include($ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake)

project(FrontEnd C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(PICOTOOL_FORCE_FETCH_FROM_GIT ON)
pico_sdk_init()

add_compile_options(-w)

add_executable(FrontEnd
	sprites/sprites.c
	src/FrontEnd.cpp
	src/BackEnd.cpp
	src/display/st7789.cpp
	pio/st7789_lcd.pio
)

target_include_directories(FrontEnd PRIVATE
	${CMAKE_CURRENT_LIST_DIR}/include
	${CMAKE_CURRENT_LIST_DIR}/sprites
	${CMAKE_CURRENT_LIST_DIR}/src
)

pico_enable_stdio_usb(FrontEnd 1)
pico_enable_stdio_uart(FrontEnd 1)

pico_generate_pio_header(FrontEnd ${CMAKE_CURRENT_LIST_DIR}/pio/st7789_lcd.pio)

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
