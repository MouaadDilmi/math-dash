# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Board: Raspberry Pi Pico 2 W
set(PICO_BOARD pico2_w CACHE STRING "Board type")

include(pico_sdk_import.cmake)
project(math_dash C CXX ASM)
pico_sdk_init()

add_executable(math_dash math_dash.cpp)

target_include_directories(math_dash PRIVATE ${CMAKE_CURRENT_LIST_DIR})

target_link_libraries(math_dash
    pico_stdlib
    pico_rand
    hardware_i2c
    hardware_pwm
)

pico_enable_stdio_usb(math_dash 1)
pico_enable_stdio_uart(math_dash 0)
pico_add_extra_outputs(math_dash)
