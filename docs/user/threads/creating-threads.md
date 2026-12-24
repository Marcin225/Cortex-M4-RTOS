# Creating Threads

Each thread requires:

- a thread entry function,
- an `OSThread` control block,
- a stack buffer,
- a scheduling priority.

Threads are created with `OS_Thread_Create()` after `OS_Init()` and before `OS_Start()`.

## Thread Entry Function

A thread entry function takes no arguments and does not return:

```c
static void ExampleThreadEntry(void)
{
    for (;;) {
        /* Thread work */

        OS_Delay(100);
    }
}
```

Every thread function must contain a persistent execution loop. Returning from a thread function is not supported and may cause a processor fault.

A thread should block or call `OS_Delay()` when it has no work to perform. A continuously running thread prevents lower-priority threads from executing.

## Thread Storage

A separate control block and stack must be provided for each thread:

```c
#define EXAMPLE_THREAD_STACK_WORDS 256

OSThread exampleThreadControlBlock;

_Alignas(8)
uint32_t exampleThreadStack[EXAMPLE_THREAD_STACK_WORDS];
```

The stack is declared as an array of 32-bit words and aligned to an 8-byte boundary as required by the Cortex-M exception model.

`EXAMPLE_THREAD_STACK_WORDS` specifies the number of array elements, not the number of bytes. In this example, 256 words provide 1024 bytes of stack memory.

The control block and stack must remain valid for the entire lifetime of the thread.

## Creating a Thread

`OS_Thread_Create()` uses the following parameters:

```c
void OS_Thread_Create(
    OSThread *threadControlBlock,     // thread control block
    OSThreadHandler threadHandler,    // thread entry function
    uint8_t priority,                 // scheduling priority
    void *stkMem,                     // stack buffer
    size_t stkSize                    // stack size in bytes
);
```

A thread can be created with:

```c
OS_Thread_Create(
    &exampleThreadControlBlock,
    ExampleThreadEntry,
    2,
    exampleThreadStack,
    sizeof(exampleThreadStack)
);
```

`sizeof(exampleThreadStack)` passes the complete stack size in bytes.

Calling `OS_Thread_Create()` initializes the control block and initial stack context, then makes the thread ready for scheduling.

## Thread Priority

Priority `0` is reserved for the idle thread and should not be assigned to application threads.

With the default configuration, application priorities range from `1` to `15`. A higher numeric value represents a higher scheduling priority.

Threads with the same priority are scheduled in round-robin order. A continuously ready high-priority thread can prevent lower-priority threads from executing.

## Stack Size

Required stack size depends on:

- function call depth,
- local variables,
- exception context,
- floating-point usage,
- library functions called by the thread.

The kernel does not determine the required size automatically. Stack usage should be measured during testing and additional safety margin should be retained.

See [Stack Monitoring](../diagnostics/stack-monitoring.md) for information about checking unused stack space.

## Organizing Thread Code

Thread functions, control blocks, stacks and creation calls may be placed in separate application source files.

If thread creation is moved into another module, its initialization function must still be called during the startup sequence before `OS_Start()`.