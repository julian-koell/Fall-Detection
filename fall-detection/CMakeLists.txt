# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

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
set(PICO_BOARD pico2_w CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(fall-detection C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Initialise the FreeRTOS
set(FREERTOS_KERNEL_PATH
    "${CMAKE_CURRENT_LIST_DIR}/lib/FreeRTOS-Kernel"
)
include(FreeRTOS_Kernel_import.cmake)

# Add executable. Default name is the project name, version 0.1

add_executable(fall-detection
    src/main.c
    src/drivers/mpu6050.c
    src/tasks/sensor_task.c
    src/tasks/web_server.c
    src/fall_status.c
    src/event_log.c
    src/fall_detection.c
    src/alarm_logic.c
    src/tasks/alarm_task.c
    src/freertos_hooks.c
)
pico_set_program_name(fall-detection "fall-detection")
pico_set_program_version(fall-detection "0.1")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(fall-detection 0)
pico_enable_stdio_usb(fall-detection 1)

# Add the standard library to the build
target_link_libraries(fall-detection
        pico_stdlib
        FreeRTOS-Kernel-Heap4
        hardware_i2c
        pico_cyw43_arch_lwip_sys_freertos
        )

# Add the standard include files to the build
target_include_directories(fall-detection PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/src
    ${CMAKE_CURRENT_LIST_DIR}/src/drivers
    ${CMAKE_CURRENT_LIST_DIR}/src/tasks
)

# Add any user requested libraries
#target_link_libraries(fall-detection 
#        
#        )

pico_add_extra_outputs(fall-detection)

