# Examples

This directory contains example fragments showing how the relevant parts of an application `main.c` may be organized when using the RTOS.

The examples focus on thread definitions, kernel object initialization and scheduler startup. Generated clock configuration, peripheral initialization details and interrupt handlers remain part of the target project and are not fully reproduced.

All examples use the LED connected to `GPIOA` pin `5`.

## Available Examples

| File | Description |
| :--- | :--- |
| `blink_ll.c` | Uses two threads with different priorities and delay periods to toggle the LED through the STM32 LL GPIO interface. |
| `blink_hal.c` | Shows the same two-thread setup using STM32 HAL. HAL uses a separate timer as its time base, while SysTick is configured for the RTOS. |
| `mutex.c` | Uses a mutex to prevent two different thread-controlled LED patterns from overlapping. |
| `semaphore.c` | Uses a binary semaphore to signal a consumer thread that toggles the LED. |
| `queue.c` | Uses a queue to send blink counts from a producer thread to a consumer thread. |

## Requirements

The target project must provide:

- system clock configuration,
- GPIO configuration for `GPIOA` pin `5`,
- a configured RTOS SysTick,
- RTOS processing inside `SysTick_Handler()`.

Integration requirements are described in the [Integration Guide](../docs/user/getting-started/integration.md).