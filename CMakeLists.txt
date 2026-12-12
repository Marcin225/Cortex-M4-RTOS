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
set(CMAKE_PROJECT_NAME Cortex-M4-RTOS)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# 
option(OS_TARGET_TESTS "Build RTOS target tests" OFF)

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user sources here
    RTOS/kernel/scheduler.c
    RTOS/kernel/task.c
    RTOS/kernel/rtos_assert.c
    RTOS/kernel/list.c
    RTOS/kernel/semaphore.c
    RTOS/kernel/queue.c
    RTOS/kernel/mutex.c
    RTOS/port/cortex_m4/port.c
    RTOS/port/cortex_m4/portasm.s
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined include paths
    RTOS/include
    RTOS/port/cortex_m4
)

#
if(OS_TARGET_TESTS)
    target_sources(${CMAKE_PROJECT_NAME} PRIVATE
        tests/target/target_test_runner.c
        tests/target/test_delay.c
        tests/target/test_fpu.c
        tests/target/test_stack_overflow.c
        tests/target/test_tick_overflow.c
        tests/target/stress_test.c
    )

    target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
        tests/target
    )

    target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
        OS_TARGET_TESTS
    )
endif()

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx

    # Add user defined libraries
)
