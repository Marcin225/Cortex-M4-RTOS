# Configuration

Kernel configuration is defined in `rtos_config.h`.

The current STM32L476 configuration uses:

```c
#define OS_NVIC_PRIO_BITS                       4
#define OS_MAX_SYSCALL_INTERRUPT_PRIORITY       6
#define OS_MAX_PRIORITIES                       16
```

Some values may be adjusted for the target application, while others are internal constants shared with the processor port.

## Thread Priorities

`OS_MAX_PRIORITIES` defines the number of available thread priority levels.

Priority `0` is reserved for the idle thread. With the default value of `16`, application threads may use priorities from `1` to `15`.

A higher numeric value represents a higher scheduling priority.

The scheduler stores active priorities in a 32-bit bitmap, so `OS_MAX_PRIORITIES` must not exceed `32`.

## NVIC Priority Bits

`OS_NVIC_PRIO_BITS` defines the number of interrupt priority bits implemented by the target processor.

This value must match the target NVIC configuration. The STM32L476 implements four priority bits, so the current value is `4`.

NVIC priority grouping must assign all implemented bits to preemption priority. For the STM32L476, the target uses:

```c
NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);
```

Priority grouping must be configured before `OS_Init()`.

## RTOS Interrupt Priority

`OS_MAX_SYSCALL_INTERRUPT_PRIORITY` defines the highest-urgency interrupt priority allowed to call interrupt-safe RTOS functions.

Cortex-M interrupt priorities use lower numeric values for higher urgency. With the current value of `6`:

- priorities `0` to `5` remain active during kernel critical sections and must not call RTOS functions,
- priorities `6` to `15` are masked during kernel critical sections and may call supported `FromISR` functions.

The currently available interrupt-safe operations are:

- `OS_Semaphore_GiveFromISR()`,
- `OS_Queue_PutItemFromISR()`.

Interrupt handlers must not call blocking thread functions.

## SysTick Configuration

SysTick provides the kernel time base.

The current target configures one tick as 1 ms. Changing the SysTick period changes the duration represented by `OS_Delay()` and all other tick-based timing.

The Cortex-M4 port assigns:

- SysTick priority `14`,
- PendSV priority `15`.

These priorities are configured by the port and should not be changed independently in application code.

## Derived and Internal Values

`OS_BASEPRI_MASK` is calculated from `OS_NVIC_PRIO_BITS` and `OS_MAX_SYSCALL_INTERRUPT_PRIORITY`.

It contains the encoded value written to the Cortex-M `BASEPRI` register during kernel critical sections and should not be set manually.

`OS_STACK_BASE_OFFSET` defines the byte offset of `stackBase` inside `OSThread`. The PendSV assembly handler uses this value directly.

This offset is part of the Cortex-M4 port implementation and is not an application configuration option.