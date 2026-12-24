# Building

The target firmware is built with CMake and the GNU Arm Embedded toolchain.

The root CMake configuration builds:

- STM32CubeMX-generated STM32L476 sources,
- RTOS kernel sources,
- Cortex-M4 port C and assembly sources.

## Requirements

The target build requires:

- CMake 3.22 or newer,
- Ninja,
- GNU Arm Embedded toolchain.

The cross-compilation configuration is provided by:

```text
cmake/gcc-arm-none-eabi.cmake
```

## Configuring the Build

From the repository root, configure the firmware:

```bash
cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/gcc-arm-none-eabi.cmake
```

The project uses the `Debug` build type by default.

A different build type can be selected during configuration:

```bash
cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/gcc-arm-none-eabi.cmake -DCMAKE_BUILD_TYPE=Release
```

## Building the Firmware

Build the configured project with:

```bash
cmake --build build
```

The resulting ELF file is:

```text
build/Cortex-M4-RTOS.elf
```

This file contains the firmware image and debugging symbols used by the ST-Link debugging workflow.

## Rebuilding

After changing source files, rebuild with the same command:

```bash
cmake --build build
```

CMake automatically reruns configuration when its build files change. Deleting the build directory is not required for normal rebuilds.

To clean compiled output while preserving the build configuration, use:

```bash
cmake --build build --target clean
```

## Target-Test Build

Target tests use a separate build directory and enable the `OS_TARGET_TESTS` CMake option.

Their configuration and execution are described in [Target Tests](testing/target-tests.md).

## Unit-Test Build

Host unit tests use a separate CMake project under `tests/` and do not use the ARM cross-compilation toolchain.

Instructions are provided in [Unit Tests](testing/unit-tests.md).