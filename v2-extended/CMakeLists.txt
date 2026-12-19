cmake_minimum_required(VERSION 3.13)

# Board: Raspberry Pi Pico 2 W
set(PICO_BOARD pico2_w CACHE STRING "Board type")

include(pico_sdk_import.cmake)
project(math_dash C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
pico_sdk_init()

add_executable(math_dash
    main.cpp
    lcd1602.cpp
    game_screen.cpp
    quiz_controller.cpp
)

# BUZZER_ACTIVE: 1 = active buzzer (OSEPP 3-24 V, on/off), 0 = passive buzzer or Wokwi (PWM tones)
# USE_KNOB:      1 = potentiometer on GP26 picks the level, 0 = left button picks the level
target_compile_definitions(math_dash PRIVATE BUZZER_ACTIVE=1 USE_KNOB=0)

target_include_directories(math_dash PRIVATE ${CMAKE_CURRENT_LIST_DIR})
target_link_libraries(math_dash
    pico_stdlib
    pico_rand
    hardware_i2c
    hardware_pwm
    hardware_adc
)

# Serial output on USB (real board) and on UART0 GP0/GP1 (Wokwi serial monitor)
pico_enable_stdio_usb(math_dash 1)
pico_enable_stdio_uart(math_dash 1)

pico_add_extra_outputs(math_dash)
