# Kernel Initialization

Kernel initialization prepares the scheduler, kernel objects and application threads before execution begins.

Target clocks, NVIC priority grouping and peripherals required by the application should be configured before kernel initialization.

## Startup Sequence

The required startup sequence is:

1. Call `OS_Init()`.
2. Initialize required mutexes, semaphores and queues.
3. Create application threads.
4. Call `OS_Start()`.

This order must be preserved. `OS_Init()` resets scheduler state and initializes internal lists, the processor port and the idle thread. Calling it after creating threads would overwrite the existing kernel setup and prevent the scheduler from operating correctly.

Kernel objects must be initialized before any thread attempts to use them. The available initialization functions are:

- `OS_Mutex_Init()` – initializes a mutex,
- `OS_SemaphoreBin_Init()` – initializes a binary semaphore,
- `OS_SemaphoreCount_Init()` – initializes a counting semaphore,
- `OS_Queue_Init()` – initializes a queue.

Object definitions and thread code may be placed in separate source files. Their initialization and thread creation functions must still be called during the startup sequence.

Thread creation is described in [Creating Threads](../threads/creating-threads.md).

`OS_Start()` enables the system tick and starts scheduling. Under normal operation, `OS_Start()` does not return, as control is transferred directly to the selected RTOS thread.