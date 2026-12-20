# Queues

The kernel provides blocking queues for transferring fixed-size data items between threads and from interrupt handlers.

A queue stores:

- a pointer to an application-provided buffer,
- item size and maximum item count,
- current number of stored items,
- read and write positions,
- separate wait lists for readers and writers.

Queue storage is not allocated by the kernel.

## Initialization

`OS_Queue_Init()` initializes a queue using a supplied buffer, item count and item size.

The buffer must be large enough to hold:

```text
maxItems × itemSize
```

Read and write positions are initially set to the beginning of the buffer, and both wait lists are initialized as empty.

## Circular Buffer

The queue uses `head` as the next write position and `tail` as the next read position.

After an item is written or read, the corresponding position is advanced. When it reaches `maxItems`, it wraps back to zero.

`numberOfItems` is used to distinguish between an empty and full queue.

Items are copied into and out of the queue buffer using `memcpy()`.

## Writing

`OS_Queue_PutItem()` writes an item from thread context.

If free space is available, the item is copied into the position identified by `head`. The write position and item count are then updated.

If a reader is waiting, the highest-priority reader is removed from the read wait list and returned to its ready list.

When the queue is full, the current thread is removed from its ready list, marked as `OS_THREAD_BLOCKED` and inserted into the write wait list. After being unblocked, it checks the queue again and retries the operation.

## Reading

`OS_Queue_GetItem()` reads an item from thread context.

If the queue contains data, the item at `tail` is copied into the supplied destination. The read position and item count are then updated.

If a writer is waiting, the highest-priority writer is removed from the write wait list and returned to its ready list.

When the queue is empty, the current thread is blocked and inserted into the read wait list. After being unblocked, it checks the queue again and retries the operation.

## Interrupt-Safe Writing

`OS_Queue_PutItemFromISR()` provides a non-blocking write operation for interrupt handlers.

It returns `true` when the item is inserted and `false` when the queue is full. An interrupt handler is never placed in a wait list.

If inserting an item unblocks a higher-priority reader, a context switch is requested.

Queue reading is not available from interrupt context.

## Queue Protection

Queue state, wait lists and data copies are protected by a kernel critical section.

Because item copying takes place inside the critical section, larger item sizes increase the time during which RTOS-aware interrupts remain masked.