# Queues

Queues transfer fixed-size data items and synchronize communication between threads or between an interrupt handler and a thread.

## Initializing a Queue

First, define the item type and storage capacity:

```c
typedef struct {
    uint32_t sensorId;
    int32_t value;
} SensorMessage;

#define SENSOR_QUEUE_LENGTH 8

OS_Queue_t sensorQueue;
SensorMessage sensorQueueBuffer[SENSOR_QUEUE_LENGTH];
```

Initialize the queue before using it:

```c
OS_Queue_Init(
    &sensorQueue,
    sensorQueueBuffer,
    SENSOR_QUEUE_LENGTH,
    sizeof(SensorMessage)
);
```

`SENSOR_QUEUE_LENGTH` defines how many items can be stored. `sizeof(SensorMessage)` defines the size of each item.

The queue object and its buffer must remain valid while the queue is in use.

## Writing to a Queue

`OS_Queue_PutItem()` copies one item into the queue:

```c
SensorMessage message = {
    .sensorId = 1,
    .value = 250
};

OS_Queue_PutItem(&sensorQueue, &message);
```

Changes made to `message` after this call do not affect the copy stored in the queue.

If queue space is available, the function returns after inserting the item. If the queue is full, the current thread is blocked until another thread removes an item.

There is no timeout or non-blocking write operation for thread context.

## Reading from a Queue

`OS_Queue_GetItem()` copies the oldest queued item into the supplied destination:

```c
SensorMessage message;

OS_Queue_GetItem(&sensorQueue, &message);
```

If the queue is empty, the current thread is blocked until an item becomes available.

Items are read in the same order in which they were written.

There is no timeout or non-blocking read operation.

## Writing from an Interrupt Handler

Interrupt handlers use the non-blocking `OS_Queue_PutItemFromISR()` function:

```c
bool inserted = OS_Queue_PutItemFromISR(&sensorQueue, &message);
```

The function returns:

- `true` when the item was inserted,
- `false` when the queue was full.

An interrupt handler is never blocked while waiting for queue space. The application must decide how to handle an item that could not be inserted.

Only the `FromISR` variant may be used for queue writes from interrupt context. Queue reading is not available from an interrupt handler.

The interrupt priority must be allowed to call RTOS functions, as described in [Configuration](../getting-started/configuration.md).

## Item Requirements

Every item written to a queue must match the size configured by `OS_Queue_Init()`.