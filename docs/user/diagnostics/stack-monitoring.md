# Stack Monitoring

Thread stacks are filled with the `0xA5` pattern during `OS_Thread_Create()`. The kernel uses this pattern to estimate stack usage and detect possible overflow.

## Checking Remaining Stack

`OS_GetHighWaterMark()` returns the number of unused stack bytes in the currently executing thread:

```c
size_t unusedStack = OS_GetHighWaterMark();
```

The function scans the stack from its lowest address until it finds the first word that no longer contains `0xA5A5A5A5`.

A low returned value means that the thread has used most of its available stack. A larger value indicates more remaining space.

The approximate maximum stack usage can be calculated as:

```text
maximum stack usage = configured stack size - unused stack bytes
```

`OS_GetHighWaterMark()` can only inspect the thread that calls it. It scans the stack memory, so it should not be called repeatedly from timing-critical code.

## Automatic Overflow Checks

The kernel performs two automatic checks:

- the scheduler verifies the pattern stored in the lowest stack words,
- the context-switch handler compares the saved stack pointer with the stack base.

If either check detects a possible overflow, execution enters `OS_StackOverflowHandler()`.

The handler disables interrupts, executes a debugger breakpoint and stops execution.

## Selecting a Stack Size

Stack usage should be measured while running the worst expected workload for each thread.

Testing should include:

- the deepest function call path,
- the largest local variables,
- floating-point operations,
- library functions used by the thread,
- all normal error-handling paths.

Additional safety margin should remain after testing. A stack size that only covers the highest observed usage may fail when execution follows a less common path.

Stack declaration and alignment are described in [Creating Threads](../threads/creating-threads.md).

## Detection Limits

Pattern checking is a diagnostic mechanism rather than memory protection.

A large overflow may skip the checked words, corrupt adjacent memory or trigger a processor fault before the kernel detects it. A stack word containing the same value as the initialization pattern may also be counted as unused.

The current implementation does not use the Cortex-M Memory Protection Unit to guard thread stack boundaries.