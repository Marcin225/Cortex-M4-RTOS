# Scheduling Policy

The kernel uses fixed-priority preemptive scheduling. Each thread has a priority that determines when it can execute.

A higher numeric value represents a higher scheduling priority. Priority `0` is reserved for the idle thread, while application threads can use priorities from `1` to `OS_MAX_PRIORITIES - 1`.

The scheduler always selects a thread from the highest-priority ready level.

## Ready Lists

Each priority level has a separate ready list:

```text
readyList[0]
readyList[1]
...
readyList[OS_MAX_PRIORITIES - 1]
```

Threads are stored in the list matching their current effective priority. When multiple threads share one priority, new ready threads are inserted at the end of that list.

The currently executing thread remains in its ready list. The kernel does not use a separate running state.

## Ready Priority Bitmap

`readyListBitMap` records which ready lists contain threads. Each bit represents one priority level.

A priority bit is set when a thread is inserted into the corresponding ready list:

```c
readyListBitMap |= 1UL << threadControlBlock->priority;
```

When the last thread is removed from that list, the bit is cleared.

The highest active priority is found using `OS_Port_CalculatePriorityIdx()`. On Cortex-M4, this operation uses the count-leading-zeros instruction, so the scheduler does not need to scan every priority level.

The idle thread remains ready at priority `0` and runs whenever no application thread is ready. This ensures that the scheduler always has a valid thread to select.

## Thread Selection

`OS_ChooseNextThread()` uses `readyListBitMap` to find the highest priority containing at least one ready thread.

A lower-priority thread can execute only when every higher-priority ready list is empty. A thread that remains ready at a high priority can therefore prevent lower-priority threads from executing.

The selected thread is stored in `OS_Next`. If it differs from `OS_Current`, a context switch is requested. Otherwise, the current thread continues executing.

## Equal-Priority Scheduling

Threads at the same priority are selected in round-robin order.

Each ready list uses `currentNode` to track its current position. When the scheduler selects that priority, `currentNode` moves to the next element. If it reaches `endNode`, it continues from the first thread in the list.

If the current list element is removed, `currentNode` moves to the previous element so the next selection continues correctly. New ready threads are inserted at the end of the list.

## Effective Priority

Each thread stores two priority values:

- `basePriority` – priority assigned during thread creation,
- `priority` – current effective scheduling priority.

Both values are normally equal.

Priority inheritance can temporarily raise the effective priority of a thread that owns a mutex. Scheduler operations always use the effective priority.

When the effective priority of a ready thread changes, the thread is moved to the ready list matching its new priority. If a blocked thread changes priority, it is reinserted into its wait list to preserve priority ordering.

Once priority inheritance is no longer required, the effective priority returns to `basePriority`.