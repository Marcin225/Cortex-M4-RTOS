# Synchronization Overview

The kernel provides mutexes and semaphores for coordinating thread execution.

Both mechanisms can block the current thread when an operation cannot complete immediately. Blocked threads are stored in priority-ordered wait lists, allowing the highest-priority waiting thread to be resumed first.

Mutexes protect shared resources through exclusive ownership and priority inheritance. Semaphores provide token-based signaling between threads or from an interrupt handler.

- [Mutexes](mutexes.md) – ownership, blocking and priority inheritance.
- [Semaphores](semaphores.md) – binary and counting semaphore behavior.