# Mutexes

The kernel provides non-recursive mutexes for protecting resources shared between threads.

A mutex stores:

- its current owner,
- a priority-ordered list of waiting threads.

Unlike a semaphore, a mutex has ownership and can only be released by the thread that currently owns it.

## Initialization

`OS_Mutex_Init()` creates an unlocked mutex with no owner and an empty wait list.

## Taking a Mutex

`OS_Mutex_Take()` is available only from thread context.

If the mutex is unlocked, the current thread becomes its owner and its held-mutex counter is incremented.

If another thread owns the mutex, the current thread is removed from its ready list, marked as `OS_THREAD_BLOCKED` and inserted into the mutex wait list according to its priority. Another ready thread is then selected for execution.

A thread cannot take a mutex it already owns. Attempting to do so triggers a kernel assertion.

## Priority Inheritance

If a waiting thread has a higher priority than the mutex owner, the owner inherits that priority.

The inherited value becomes the owner's effective priority. If required, the owner is moved to the appropriate ready list or repositioned in its current wait list.

The original priority remains stored in `basePriority`.

An inherited priority is kept until the thread releases its last held mutex. Its effective priority is then restored to `basePriority`.

## Giving a Mutex

`OS_Mutex_Give()` can only be called by the current mutex owner. If another thread attempts to release it, the function returns `OS_ERROR_NOT_OWNER`.

If no thread is waiting, the mutex becomes unlocked and its owner is cleared.

If the wait list is not empty, ownership is transferred directly to the highest-priority waiting thread. That thread is removed from the wait list, returned to its ready list and has its held-mutex counter incremented.

A context switch is requested when the new owner has a higher priority than the currently executing thread or when restoring the old owner's base priority changes scheduler ordering.

Mutex operations are not available from interrupt context. All mutex state and scheduler changes are performed inside a kernel critical section.