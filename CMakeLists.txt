cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME exam_2_learn)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME}
        bsp/led/led.c
        bsp/buzzer/buzzer.c
        bsp/can/can.c
        bsp/imu/imu.c
        bsp/uart/freertos_uart.c
        component/motor/motor.c
        component/remote/remote.c
        component/PID/pid.c
        component/attitude/attitude.c
        bsp/W25Q64_Flash/W25Q64_Flash.c
        FlashDB/src/fdb.c
        FlashDB/src/fdb_kvdb.c
        FlashDB/src/fdb_utils.c
        FlashDB/port/fal/src/fal.c
        FlashDB/port/fal/src/fal_flash.c
        FlashDB/port/fal/src/fal_partition.c
        FlashDB/user/fal_flash_w25q64_port.c

        cherryUSB/CherryUSB/core/usbd_core.c
        cherryUSB/CherryUSB/class/cdc/usbd_cdc_acm.c
        cherryUSB/CherryUSB/port/dwc2/usb_dc_dwc2.c
        cherryUSB/CherryUSB/port/dwc2/usb_glue_st.c

        bsp/usb_cherryUSB/bsp_usb_cdc.c
        bsp/tools/freertos_critical/freertos_critical.c
        ？/buzzer_music/buzzer_music.c
        ？/buzzer_music/buzzer_music.h


)

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Keep CubeMX's generated HAL IRQ symbol in the build without colliding with
# CherryUSB's OTG_HS_IRQHandler. The renamed handler is intentionally unused.
set_source_files_properties(
        ${CMAKE_CURRENT_SOURCE_DIR}/Core/Src/stm32h7xx_it.c
        PROPERTIES
        COMPILE_DEFINITIONS "OTG_HS_IRQHandler=HAL_OTG_HS_IRQHandler_Unused"
)



# Project headers must win over same-named headers from third-party libraries.
# Core/Inc and CherryUSB/common both contain usb_otg.h. Without BEFORE, the
# compiler picks CherryUSB's header and misses CubeMX's PCD declarations.
target_include_directories(${CMAKE_PROJECT_NAME} BEFORE PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Core/Inc
)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user sources here

)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined include paths
        bsp/led
        bsp/buzzer
        bsp/uart
        bsp/can
        bsp/imu
        component/motor
        component/remote
        component/PID
        component/attitude
        FlashDB/inc
        FlashDB/user
        FlashDB/port/fal/inc
        bsp/W25Q64_Flash

        cherryUSB/CherryUSB/common
        cherryUSB/CherryUSB/core
        cherryUSB/CherryUSB/class/cdc
        cherryUSB/CherryUSB/port/dwc2

        cherryUSB/CherryUSB/class/hub

        bsp/usb_cherryUSB

        bsp/tools/freertos_critical
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx
    m

    # Add user defined libraries
)
target_link_options(${PROJECT_NAME} PRIVATE -u _printf_float)
