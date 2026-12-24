# System Architecture

The RTOS is a statically allocated, preemptive real-time kernel designed for ARM Cortex-M4 microcontrollers. The current implementation targets the STM32L476.

The RTOS consists of two main layers:

- the platform-independent kernel,
- the processor-specific port.

The kernel implements thread management, scheduling, time management, synchronization and communication. The port provides the processor-specific operations required to run the kernel on the target architecture.

## Project Structure

The implementation is organized into the following directories:

```text
RTOS/
├── include/             Kernel interfaces and data types
├── kernel/              Platform-independent kernel implementation
└── port/cortex_m4/      Cortex-M4-specific implementation
```

The platform-independent kernel is implemented in C. The processor context-switch handler is implemented in ARM assembly.

## Kernel Structure

The kernel is divided into modules with separate responsibilities:

- `scheduler.c` – scheduling, system tick management and delayed threads,
- `task.c` – thread creation and stack diagnostics,
- `list.c` – intrusive list operations,
- `mutex.c` – mutex ownership and priority inheritance,
- `semaphore.c` – binary and counting semaphores,
- `queue.c` – blocking fixed-size message queues,
- `rtos_assert.c` – kernel assertion handling.

The modules share thread control blocks and internal lists. Processor-specific operations are accessed through the port interface instead of being implemented directly in the kernel.

## Thread Model

Each thread is represented by an `OSThread` control block containing:

- the saved stack pointer,
- stack address and size,
- current effective priority,
- base priority,
- number of held mutexes,
- current scheduler state,
- an intrusive list node.

Thread control blocks and stacks are supplied by the code using the RTOS. The kernel does not allocate them dynamically.

A thread can be in one of three states:

- `OS_THREAD_READY`,
- `OS_THREAD_DELAYED`,
- `OS_THREAD_BLOCKED`.

A ready thread can be selected for execution. A delayed thread is waiting for a specified system tick. A blocked thread is waiting for a mutex, semaphore or queue operation.

The kernel creates an idle thread during initialization. It runs at priority `0` whenever no other thread is ready.

## Scheduling

The kernel uses fixed-priority preemptive scheduling.

Priority `0` is reserved for the idle thread. The remaining priority levels are available to other threads. A higher numeric value represents a higher scheduling priority.

Each priority level has a separate ready list. A bitmap records which ready lists contain threads and allows the scheduler to locate the highest ready priority.

Threads at the same priority are selected in round-robin order.

The scheduler stores references to:

- `OS_Current` – the currently executing thread,
- `OS_Next` – the thread selected for subsequent execution.

When `OS_Current` and `OS_Next` differ, the scheduler requests a context switch through the processor port.

## Time Management

The kernel maintains a 32-bit system tick counter.

Threads delayed with `OS_Delay()` are removed from their ready list and placed in a list ordered by wake time. Once the requested wake tick is reached, the thread is returned to its corresponding ready list.

Two delayed lists are used to preserve correct ordering when the tick counter wraps around.

SysTick is used as the timing source for the current Cortex-M4 port.

## Synchronization and Communication

The kernel provides:

- non-recursive mutexes,
- binary semaphores,
- counting semaphores,
- fixed-size message queues.

Mutexes implement priority inheritance to reduce priority inversion.

Semaphores use priority-ordered wait lists and support signaling from both thread and interrupt context.

Queues use an externally supplied circular buffer. Separate wait lists are maintained for threads waiting to read and threads waiting to write.

When an operation makes a kernel object available, the highest-priority waiting thread is returned to the ready state.

## Internal Lists

The kernel uses intrusive doubly linked lists.

Each thread control block contains a single list node. This node is moved between:

- ready lists,
- delayed lists,
- mutex wait lists,
- semaphore wait lists,
- queue read wait lists,
- queue write wait lists.

A thread belongs to one scheduler or wait list at a time.

Embedding the list node in the thread control block avoids separate list-node allocation and allows a known thread to be removed from a list in constant time.

## Processor Port

The port layer provides the processor-specific operations required by the kernel:

- initial thread stack preparation,
- exception priority configuration,
- context-switch requests,
- critical-section handling,
- interrupt-context detection,
- priority bitmap operations,
- processor-specific wait and breakpoint instructions.

The current port uses:

- SysTick as the system tick source,
- PendSV for context switching,
- `BASEPRI` for kernel critical sections,
- the Process Stack Pointer for thread stacks.

The kernel accesses these mechanisms only through the port interface.

## Memory Model

The RTOS does not use dynamic memory allocation.

Memory for thread control blocks, thread stacks, synchronization objects and queue buffers is supplied externally and must remain valid while the corresponding object is in use.

Thread stacks are initialized with the `0xA5` pattern. The pattern is used to measure unused stack space and detect corruption near the stack boundary.

This model keeps kernel memory usage explicit and independent of a runtime allocator.

## Kernel Initialization

`OS_Init()` prepares the scheduler, internal kernel structures, processor port and idle thread.

After kernel initialization, the required synchronization and communication objects are initialized and application threads are created with `OS_Thread_Create()`. Each thread is provided with a control block, entry function, priority and stack memory.

Thread definitions and creation logic may be kept together or separated into dedicated application modules. Their location does not affect the kernel and no specific application directory structure is required.

`OS_Start()` enables the system tick, selects the highest-priority ready thread and requests the first context switch. After the processor port restores its context, the selected thread begins execution.