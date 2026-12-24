# Scheduler Overview

This section describes how the kernel selects which thread runs, tracks time and switches thread contexts.

The scheduler documentation is divided into:

- [Scheduling Policy](scheduling-policy.md) – priority-based thread selection, ready lists, ready bitmap and round-robin scheduling,
- [Time Management](time-management.md) – system tick processing, thread delays and tick counter overflow,
- [Context Switching](context-switching.md) – context-switch requests, saving the current thread and restoring the next thread.