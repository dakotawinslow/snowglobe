# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
file(GLOB SRC_FILES CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/src/*.cpp)

set(PICO_BOARD snowglobe_board)
set(PICO_BOARD_HEADER_DIRS ${CMAKE_CURRENT_LIST_DIR}/boards)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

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

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(snowglobe C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()


# Add executable. Default name is the project name, version 0.1

add_executable(snowglobe
    snowglobe.cpp
    ${SRC_FILES})

pico_set_program_name(snowglobe "snowglobe")
pico_set_program_version(snowglobe "0.1")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(snowglobe 0)
pico_enable_stdio_usb(snowglobe 1)

pico_generate_pio_header(snowglobe ${CMAKE_CURRENT_LIST_DIR}/hello.pio)
pico_generate_pio_header(snowglobe ${CMAKE_CURRENT_LIST_DIR}/src/buttons.pio)

# Add the standard library to the build
target_link_libraries(snowglobe
        pico_stdlib
        pico_low_power
        hardware_gpio
        hardware_spi
        hardware_sync
        hardware_dma
        hardware_pwm
        hardware_i2c
        hardware_pio
        hardware_clocks)

# Add the standard include files to the build
target_include_directories(snowglobe PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

# Pass cmake -DHELLO_PIO_LED_PIN=x, where x is the pin you want to use
if(HELLO_PIO_LED_PIN)
        target_compile_definitions(snowglobe PRIVATE
                HELLO_PIO_LED_PIN=${HELLO_PIO_LED_PIN}
        )
endif()

pico_add_extra_outputs(snowglobe)


# Memory usage reporting after every build:
#  - linker prints used/remaining bytes per region (FLASH, RAM, ...)
#  - arm-none-eabi-size prints text/data/bss for the ELF
target_link_options(snowglobe PRIVATE -Wl,--print-memory-usage)

if(NOT CMAKE_SIZE)
    find_program(CMAKE_SIZE NAMES arm-none-eabi-size size)
endif()
if(CMAKE_SIZE)
    add_custom_command(TARGET snowglobe POST_BUILD
        COMMAND ${CMAKE_SIZE} $<TARGET_FILE:snowglobe>
        COMMENT "Memory usage (flash = text+data, RAM = data+bss):"
        VERBATIM)
endif()
