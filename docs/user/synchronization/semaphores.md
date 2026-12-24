# Semaphores

Semaphores provide token-based synchronization between threads and interrupt handlers.

A thread takes a token before continuing. If no token is available, the thread is blocked until another thread or interrupt handler gives the semaphore.

Unlike a mutex, a semaphore has no owner.

## Initializing a Binary Semaphore

Declare an `OS_Semaphore_t` object and initialize it with `OS_SemaphoreBin_Init()`:

```c
OS_Semaphore_t binarySemaphore;

OS_SemaphoreBin_Init(&binarySemaphore);
```

A binary semaphore has a maximum count of `1`.

The current implementation initializes it with one available token. The first take operation therefore completes immediately.

## Initializing a Counting Semaphore

A counting semaphore allows multiple tokens to be available:

```c
#define RESOURCE_COUNT 4

OS_Semaphore_t resourceSemaphore;

OS_SemaphoreCount_Init(&resourceSemaphore, RESOURCE_COUNT);
```

The value passed to `OS_SemaphoreCount_Init()` defines the maximum token count and must be greater than zero.

The initial count is set to the same value, so a newly initialized counting semaphore starts with all tokens available.

## Taking a Semaphore

`OS_Semaphore_Take()` takes one token:

```c
OS_Semaphore_Take(&resourceSemaphore);
```

If a token is available, the count is decreased and execution continues.

If the count is zero, the current thread is blocked until the semaphore is given. There is no timeout or non-blocking take operation.

Taking a semaphore is available only from thread context.

## Giving a Semaphore

A semaphore is given from thread context with:

```c
OS_Semaphore_Give(&resourceSemaphore);
```

If a thread is waiting, the highest-priority waiting thread is made ready. Otherwise, the token count is incremented by one, up to its configured maximum.

Giving a semaphore that already contains its maximum number of tokens does not increase the count further.

## Giving from an Interrupt Handler

An interrupt handler gives a semaphore with:

```c
OS_Semaphore_GiveFromISR(&binarySemaphore);
```

Only the `FromISR` variant may be called from interrupt context. The interrupt priority must also be allowed to use RTOS functions, as described in [Configuration](../getting-started/configuration.md).

A semaphore cannot be taken from an interrupt handler.

## Usage Notes

The semaphore object must remain valid while it is in use.

Semaphores are suitable for event signaling and counting available resources. A mutex should be used instead when exclusive resource ownership and priority inheritance are required.