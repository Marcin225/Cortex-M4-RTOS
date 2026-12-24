# User Guide

This guide describes how to integrate and use the RTOS in an embedded application.

The RTOS provides preemptive thread scheduling, thread delays, mutexes, semaphores, fixed-size queues and operations available from interrupt context. The current processor port supports ARM Cortex-M4 and is used with the STM32L476 target.

RTOS objects use memory supplied by the application. Requirements for each object are described in the corresponding section.

## Getting Started

- [Integration](getting-started/integration.md) – adding the RTOS to a target project.
- [Initialization](getting-started/initialization.md) – initializing and starting the kernel.
- [Configuration](getting-started/configuration.md) – available kernel settings and target requirements.

## Threads

- [Creating Threads](threads/creating-threads.md) – creating and configuring application threads.
- [Thread Delays](threads/delays.md) – pausing the current thread for a selected period.

## Synchronization and Communication

- [Mutexes](synchronization/mutexes.md) – controlling access to resources shared between threads.
- [Semaphores](synchronization/semaphores.md) – signaling between threads and from interrupt handlers.
- [Queues](communication/queues.md) – sending data between threads and from interrupt handlers.

## Diagnostics

- [Assertions](diagnostics/assertions.md) – kernel behavior after detecting an invalid operation.
- [Stack Monitoring](diagnostics/stack-monitoring.md) – checking thread stack usage and possible overflow.