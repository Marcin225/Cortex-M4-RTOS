# Cortex-M4 RTOS

Cortex-M4 RTOS is a preemptive real-time operating system implemented in C and ARM assembly.

The current port targets the STM32L476 and provides fixed-priority scheduling, synchronization, fixed-size queues, ISR semaphore signaling and queue writes, and FPU context preservation without dynamic memory allocation.

## Features

- fixed-priority preemptive scheduling with round-robin execution for equal-priority threads
- constant-time highest ready priority lookup using per-priority ready lists and a priority bitmap
- PendSV context switching with FPU register saving when used
- thread delays with 32-bit tick overflow handling
- non-recursive mutexes with direct priority inheritance, ownership handoff and priority restoration
- binary and counting semaphores with priority-ordered waiters and signaling from thread or ISR context
- fixed-size blocking queues with separate reader and writer wait lists and non-blocking ISR writes
- `BASEPRI` critical sections that protect kernel state while higher-urgency interrupts remain enabled
- static allocation for thread stacks and kernel objects
- stack high-water mark measurement, guard-pattern validation and stack-pointer boundary checks
- low-power idle execution using the Cortex-M `WFI` instruction

## Stress Test

To validate the RTOS under sustained concurrent load, a one-hour hardware stress test was performed with 19 threads and continuous interrupt activity.

The workload covers scheduler progress, context switching, blocking queues, message integrity, counting semaphore limits, mutex ownership and priority inheritance, FPU context preservation, ISR queue and semaphore operations, and stack integrity.

The run completed with `TEST_PASS`, zero detected errors, and no duplicated or lost queue messages.

<p align="center">
  <img src="docs/images/stress-test-one-hour-short.png" alt="One-hour stress test result">
</p>

Kernel logic is also covered by host unit tests, while processor-dependent behavior is verified through dedicated target tests. Unit tests run automatically through GitHub Actions.

[Complete testing documentation](docs/development/testing/overview.md)  
[Detailed stress test documentation](docs/development/testing/stress-test.md)

## Examples

The [`examples/`](examples/README.md) directory provides a quick integration reference with `main.c` code fragments covering STM32 LL and HAL setup, thread creation and delays, mutexes, semaphores and queues.

## Documentation

Complete documentation is available in the [`docs/`](docs/README.md) directory.

- [User Guide](docs/user/user-guide.md): integration, configuration and API usage
- [Kernel Internals](docs/internals/architecture/system-architecture.md): kernel design and implementation
- [Development and Testing](docs/README.md#development): building and verification
- [Current Limitations](docs/internals/limitations.md): current implementation constraints