# Limitations

This document lists the current functional and implementation limits of the RTOS.

## Platform Support

Only one processor port is currently implemented.

The Cortex-M4 port is used with the STM32L476 and depends on STM32L4 device headers and LL functions. It is therefore not yet a completely target-independent Cortex-M4 port.

Supporting another processor or Cortex-M4 platform requires a separate port implementation or removal of the STM32L4-specific dependencies.

## Thread Lifecycle

Threads are expected to remain active for the lifetime of the system.

The kernel does not currently provide:

- thread deletion,
- thread termination,
- explicit thread suspension and resumption.

Thread entry functions must not return.

## Scheduling

The scheduler supports fixed-priority scheduling with round-robin selection between threads at the same priority.

A continuously ready high-priority thread can prevent lower-priority threads from executing. The kernel does not provide deadline-based scheduling or automatic starvation prevention.

The current configuration provides 16 priority levels, with priority `0` reserved for the idle thread.

## Time Management

`OS_Delay()` provides relative thread delays based on the system tick.

The kernel does not provide:

- absolute deadlines,
- software timers,
- timed mutex operations,
- timed semaphore operations,
- timed queue operations.

A thread waiting for a kernel object remains blocked until the required operation completes.

## Mutexes

Mutexes are non-recursive and available only from thread context.

Priority inheritance is applied directly between a waiting thread and the mutex owner. Inherited priority is not propagated through a chain of mutex owners.

When a thread owns multiple mutexes, its base priority is restored only after the last mutex is released. Effective priority is not recalculated from threads still waiting on the remaining mutexes.

## Semaphores

Semaphore initialization always sets the current count to its maximum value. A separate initial count cannot be specified.

Semaphore count and maximum count use `uint8_t`, limiting counting semaphores to 255 tokens.

The API does not provide non-blocking or timed semaphore take operations.

## Queues

Queues use fixed-size items and an externally supplied buffer.

Thread read and write operations block indefinitely when the queue is empty or full. Only queue writing is available from interrupt context.

Queue data is copied while the kernel critical section is active. Large item sizes therefore increase the time during which RTOS-aware interrupts remain masked.

The maximum queue capacity is limited by the `uint16_t` item counter.

## Memory Protection

The kernel does not use the Cortex-M Memory Protection Unit.

Threads share one address space and can access kernel data, other thread stacks and peripheral registers. A faulty pointer or stack overflow can corrupt unrelated memory.

Stack overflow detection is diagnostic only. A large overflow may corrupt memory or trigger a processor fault before the kernel handler is reached.

## Error Handling

Failed assertions and detected stack overflows stop system execution.

The handlers disable interrupts, execute a debugger breakpoint and enter an infinite loop. The kernel does not provide runtime recovery, error callbacks or persistent diagnostic logging.