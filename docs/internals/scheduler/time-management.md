# Time Management

The scheduler uses a 32-bit tick counter to measure time and manage thread delays.

The kernel operates in ticks, where the duration of each tick depends on SysTick configuration. The current target uses a 1 ms tick, so the counter wraps approximately every 49.7 days.

## Tick Processing

`OS_TickCtr` stores the current tick value and is initialized during `OS_Init()`.

`OS_IncrementTick()` is called from the SysTick handler while the kernel critical section is active. It increments the counter and handles delayed-list switching when the counter overflows.

The current tick value can be read using `OS_GetTickCount()`.

## Thread Delays

`OS_Delay()` suspends the currently executing thread for a specified number of ticks.

The function calculates the wake tick by adding the requested delay to the current tick value. The wake tick is stored in the thread list node.

The current thread is removed from its ready list, marked as `OS_THREAD_DELAYED` and inserted into a delayed list ordered by wake tick. The scheduler then selects another ready thread and requests a context switch.

Operations that modify scheduler state and internal lists are performed inside a kernel critical section.

Before selecting the next thread, `OS_ChooseNextThread()` checks delayed threads starting from the earliest wake tick. Every thread whose wake time has been reached is removed from the delayed list and returned to the ready list matching its priority.

Threads are checked in wake-time order. If the first thread has not reached its wake tick, no following thread can be ready, so the scheduler stops checking the list.

A thread returned to a ready list does not necessarily start executing immediately. Its execution depends on the priorities of other ready threads.

## Tick Counter Overflow

The scheduler maintains two delayed lists to handle the 32-bit tick counter overflow:

- a current delayed list for wake ticks in the present counter cycle,
- an overflow delayed list for wake ticks after the counter wraps.

When `OS_Delay()` calculates a wake tick lower than the current tick value, the addition crossed `UINT32_MAX`. The thread is therefore inserted into the overflow delayed list.

When `OS_TickCtr` reaches `UINT32_MAX`, `OS_IncrementTick()` swaps `delayedListPointer` with `overflowListPointer` before incrementing the counter to `0`.

The previous overflow list becomes the current delayed list, while the previous current list becomes the overflow list.