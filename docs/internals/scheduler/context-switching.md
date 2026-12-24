# Context Switching

A context switch replaces the currently executing thread with the thread selected by the scheduler.

The scheduler selects the next thread in `OS_ChooseNextThread()` and stores it in `OS_Next`. If `OS_Next` differs from `OS_Current`, `OS_Scheduler_RequestContextSwitch()` requests a PendSV exception through the processor port.

PendSV is configured with the lowest exception priority. The context switch is therefore deferred until higher-priority interrupt handlers have completed and the kernel critical section has been exited.

## Context Switch Request

A context switch may be requested when:

- the scheduler is started,
- the current thread calls `OS_Delay()`,
- the current thread blocks on a mutex, semaphore or queue,
- an operation unblocks a higher-priority thread,
- tick processing makes a delayed thread ready.

Setting PendSV to pending does not switch the thread immediately. The processor enters `PendSV_Handler` when no higher-priority exception is active and its priority is not masked.

## Context Storage

Each thread control block stores the saved Process Stack Pointer:

```c
typedef struct {
    uint32_t *sp;
    /* remaining thread state */
} OSThread;
```

The `sp` field must remain the first member of `OSThread` because the assembly handler accesses it at offset `0`.

Thread mode uses the Process Stack Pointer (PSP). Exception handlers use the Main Stack Pointer (MSP), allowing PendSV to modify the thread stack without using it for handler execution.

## Saved Context

Cortex-M hardware automatically saves the following registers when an exception is entered:

- `R0`–`R3`,
- `R12`,
- `LR`,
- `PC`,
- `xPSR`.

The PendSV handler saves the remaining thread context:

- `R4`–`R11`,
- `EXC_RETURN`,
- `S16`–`S31` when floating-point context is active.

## Saving the Current Thread

`PendSV_Handler` first raises `BASEPRI` to the kernel interrupt threshold. This prevents RTOS-aware interrupts from modifying scheduler state during the switch.

If `OS_Current` is not `NULL`, the handler:

1. reads the current thread stack pointer from PSP,
2. checks the floating-point frame type,
3. saves `S16`–`S31` when required,
4. saves `R4`–`R11` and `EXC_RETURN`,
5. stores the resulting stack pointer in `OS_Current->sp`,
6. checks whether the saved stack pointer crossed the thread stack boundary.

The `EXC_RETURN` value is held in `LR` while PendSV executes. Bit 4 indicates whether the exception uses a basic or extended floating-point frame.

When an extended frame is active, Cortex-M hardware preserves the lower floating-point context while the handler explicitly saves `S16`–`S31`.

## Selecting the Next Context

After saving the current thread, the handler assigns:

```c
OS_Current = OS_Next;
```

The scheduler has already selected `OS_Next` before PendSV begins. The assembly handler does not make scheduling decisions and is responsible only for replacing the processor context.

This separation keeps scheduling policy in the platform-independent kernel and context restoration in the processor port.

## Restoring the Next Thread

To restore the selected thread, the handler:

1. loads `OS_Current->sp`,
2. restores `R4`–`R11` and `EXC_RETURN`,
3. restores `S16`–`S31` when required,
4. writes the updated stack pointer to PSP,
5. removes the kernel interrupt mask,
6. returns using the restored `EXC_RETURN`.

The exception return causes Cortex-M hardware to restore the remaining context from the thread stack and resume execution in Thread mode.

## First Context Switch

Before the scheduler starts, `OS_Current` is `NULL`.

During the first PendSV exception, the save operation is skipped because there is no previous thread context. The handler assigns `OS_Next` to `OS_Current` and restores the initial context prepared by `OS_Port_InitStack()`.

The initial stack frame contains values in the same format expected by the restore path, including:

- the thread entry address in `PC`,
- the Thumb-state bit in `xPSR`,
- an initial `EXC_RETURN`,
- storage for the software-saved registers.

This allows the first thread to start through the same restoration path used by subsequent context switches.

## Stack Boundary Check

After saving the current context, the handler compares the resulting stack pointer with the thread stack base.

The assembly code obtains `stackBase` through `OS_STACK_BASE_OFFSET`. A compile-time assertion verifies that this value matches the actual field offset in `OSThread`.

If the saved stack pointer is below the stack base, execution branches to `OS_StackOverflowHandler()`.

This is a diagnostic check rather than complete memory protection. Context data is written before the boundary comparison, so a larger overflow may corrupt adjacent memory or trigger a fault, potentially escalating to `HardFault`, before `OS_StackOverflowHandler()` is reached.

Additional pattern-based stack checks are performed by the kernel outside the PendSV handler.

## Context Switch Requirements

The context-switch implementation requires:

- the `sp` field to remain the first member of `OSThread`,
- the offset of `stackBase` to match `OS_STACK_BASE_OFFSET`,
- the initial thread stack pointer to be aligned to an 8-byte boundary,
- the initial stack frame to use the layout expected by `PendSV_Handler`,
- `OS_Next` to reference a valid ready thread before PendSV executes,
- thread entry functions not to return.

The assembly handler accesses thread control block fields using fixed byte offsets and restores registers in a fixed order. If the `OSThread` field layout or the stack frame created by `OS_Port_InitStack()` changes, the corresponding assembly code must also be updated.