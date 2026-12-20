# Semaphores

The kernel provides binary and counting semaphores for signaling between threads and interrupt handlers.

A semaphore stores:

- the current token count,
- the maximum token count,
- a priority-ordered list of waiting threads.

Semaphores do not have an owner. Any valid execution context may give a semaphore using the appropriate API function.

## Initialization

`OS_SemaphoreBin_Init()` creates a binary semaphore with a maximum count of `1`.

`OS_SemaphoreCount_Init()` creates a counting semaphore with a caller-provided maximum count.

Both functions initialize the current count to its maximum value. A newly initialized semaphore is therefore fully available.

## Taking a Semaphore

`OS_Semaphore_Take()` is available only from thread context.

If at least one token is available, the count is decremented and the thread continues execution.

If the count is zero, the current thread is removed from its ready list, marked as `OS_THREAD_BLOCKED` and inserted into the semaphore wait list. The wait list is ordered by priority, and another ready thread is selected for execution.

## Giving a Semaphore

`OS_Semaphore_Give()` gives a semaphore from thread context. `OS_Semaphore_GiveFromISR()` provides the same operation for interrupt handlers.

If no thread is waiting, the count is incremented up to `maxCount`. Giving an already full semaphore does not increase its count further.

If threads are waiting, the highest-priority thread is removed from the wait list and returned to its ready list. The token is transferred directly to that thread, so the semaphore count is not incremented.

A context switch is requested when the unblocked thread has a higher priority than the currently executing thread.

All semaphore state changes are performed inside a kernel critical section.