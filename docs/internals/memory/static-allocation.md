# Static Allocation

The RTOS does not use a dynamic memory allocator. Memory required by threads, synchronization objects and queues is supplied by the code using the kernel.

This keeps kernel memory usage known before the scheduler starts and avoids allocation failures, heap fragmentation and variable allocator execution time.

## Thread Memory

Each application thread requires:

- an `OSThread` control block,
- a stack buffer.

Both objects are passed to `OS_Thread_Create()`. The kernel initializes the control block, prepares the initial stack frame and stores the stack address and size.

The control block and stack memory must remain valid for the entire lifetime of the thread. Thread deletion is not currently supported, so this memory cannot be released or reused after thread creation.

The idle thread is an exception. Its control block and stack are allocated internally by the scheduler.

## Kernel Objects

Mutexes, semaphores and queues are also created from externally supplied objects.

The kernel initializes these objects in place and does not take ownership of their storage. Their memory must remain valid while they are in use or while any thread is waiting on them.

Queues require an additional data buffer supplied during initialization. The queue stores a pointer to this buffer and copies items into and out of it.

## Internal Storage

Scheduler lists and the ready-priority bitmap are allocated statically inside the kernel.

Each thread control block contains its own list node. The same node is moved between ready, delayed and synchronization wait lists as thread state changes.

Embedding list nodes directly in thread control blocks removes the need to allocate separate list elements.