# Stack Management

Each thread uses a separate stack supplied during thread creation.

Cortex-M stacks grow from higher to lower addresses. `OSThread` stores the stack base, total size and saved stack pointer.

## Stack Initialization

`OS_Thread_Create()` fills the supplied stack memory with the `0xA5` pattern and passes it to `OS_Port_InitStack()`.

The Cortex-M4 port aligns the initial stack pointer down to an 8-byte boundary and creates the context required for the first thread restore.

The initial context occupies 17 32-bit words:

- 8 words for the hardware exception frame,
- 9 words for `R4`–`R11` and `EXC_RETURN`.

Stack memory must also provide enough space for function calls, local variables, the hardware exception frame and floating-point context when the FPU is used.

The kernel currently checks only that stack size is greater than zero. Providing a correctly aligned and sufficiently large stack remains the responsibility of the code creating the thread.

## Stack Usage Measurement

The `0xA5` initialization pattern is used to estimate maximum stack usage.

`OS_GetHighWaterMark()` scans the current thread stack from its lowest address and counts words that still contain `0xA5A5A5A5`.

The returned value is the number of unused stack bytes between the stack base and the first modified word. A small value indicates that the thread has used most of its available stack.

This is a diagnostic measurement. A word written with the same value as the initialization pattern may still be counted as unused.

## Stack Overflow Detection

The kernel uses two stack overflow checks.

`OS_Task_CheckStackPattern()` verifies that the lowest four stack words still contain the initialization pattern. The scheduler calls this function for the current thread before selecting the next thread.

PendSV also compares the saved stack pointer with `stackBase` after saving the current context. If the stack pointer is below the configured boundary, execution enters `OS_StackOverflowHandler()`.

Neither check provides complete memory protection. A large stack overflow may skip the checked pattern, overwrite adjacent memory or trigger a processor fault before the kernel detects it.

## Overflow Handling

`OS_StackOverflowHandler()`:

- disables interrupts,
- executes a debugger breakpoint,
- stops execution in an infinite loop.

The kernel does not attempt to recover from stack overflow. Hardware stack protection through the Cortex-M Memory Protection Unit is not currently implemented.