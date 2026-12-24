# Mutexes

A mutex protects a resource that must not be accessed by multiple threads at the same time.

Mutexes have ownership. A thread that successfully takes a mutex becomes its owner and must release it after finishing access to the protected resource.

## Initializing a Mutex

Declare an `OS_Mutex_t` object and call `OS_Mutex_Init()` before using it:

```c
OS_Mutex_t sharedResourceMutex;
OS_Mutex_Init(&sharedResourceMutex);
```

The mutex object must remain valid while it is in use.

## Taking a Mutex

`OS_Mutex_Take()` waits until the mutex becomes available:

```c
OS_Mutex_Take(&sharedResourceMutex);
```

If the mutex is unlocked, the current thread becomes its owner and continues execution.

If another thread owns it, the current thread is blocked until ownership is transferred to it. There is no timeout or non-blocking take operation.

## Releasing a Mutex

The owner releases the mutex with:

```c
OS_Status_t status = OS_Mutex_Give(&sharedResourceMutex);
```

The function returns:

- `OS_OK` when the mutex is released successfully.
- `OS_ERROR_NOT_OWNER` when the calling thread does not own the mutex.

A mutex must be released by the same thread that took it.

## Protecting a Resource

A typical protected operation follows this sequence:

```c
OS_Mutex_Take(&sharedResourceMutex);

/* Access shared resource */

OS_Status_t status = OS_Mutex_Give(&sharedResourceMutex);

if (status != OS_OK) {
    /* Handle incorrect ownership */
}
```

Code executed while holding a mutex should be kept short. A thread should avoid long delays or blocking operations before releasing it.

## Priority Inheritance

Mutexes use priority inheritance to reduce priority inversion.

If a high-priority thread waits for a mutex owned by a lower-priority thread, the owner temporarily receives the higher priority. Its original priority is restored after it releases its last held mutex.

Priority inheritance does not prevent deadlocks. When multiple mutexes are used, every thread should take them in a consistent order.

## Usage Restrictions

Mutexes are:

- available only from thread context,
- non-recursive,
- released only by their owner.

A thread must not attempt to take a mutex it already owns. Recursive use triggers a kernel assertion.

Mutex functions must not be called from interrupt handlers.