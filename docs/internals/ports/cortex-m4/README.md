# Cortex-M4 Port

The Cortex-M4 port implements processor-specific operations required by the kernel. The current implementation is used with the STM32L476 and depends on CMSIS, STM32L4 device headers and STM32L4 LL functions.

The port consists of:

- `port.h` – interface used by kernel modules,
- `port.c` – stack initialization, exception configuration and processor operations,
- `portasm.s` – PendSV context-switch handler.

## Initial Thread Stack

`OS_Port_InitStack()` prepares the initial stack frame used when a thread is started for the first time.

The top of the supplied stack memory is aligned down to an 8-byte boundary as required by the Cortex-M exception model.

The initial hardware frame contains:

- `xPSR` with the Thumb-state bit set,
- thread entry address in `PC`,
- initial values for `LR`, `R12` and `R0`–`R3`.

The initial software frame contains:

- `R4`–`R11`,
- `EXC_RETURN`.

`EXC_RETURN` is initialized to `0xFFFFFFFD`, which returns to Thread mode using `PSP` and expects a basic exception frame.

Register values that are not required during initial thread startup are filled with recognizable debug patterns.

The resulting stack pointer is stored in the thread control block and later used by the PendSV restore.

## Exception Configuration

`OS_Port_Init()` configures PendSV and SysTick priorities in the Cortex-M System Handler Priority Register.

The current priority configuration is:

- PendSV priority `15`,
- SysTick priority `14`.

PendSV uses the lowest available priority so context switching is deferred until higher-priority exceptions have completed.

SysTick runs one priority level above PendSV, so if both exceptions are pending at the same time, tick processing runs first.

The current configuration assumes four implemented NVIC priority bits, as defined by `OS_NVIC_PRIO_BITS`.

## Context-Switch Request

`OS_Port_RequestContextSwitch()` sets the PendSV pending bit in the Interrupt Control and State Register.

Setting this bit requests a context switch but does not execute it immediately. PendSV runs when no higher-priority exception is active and its priority is not masked.

The scheduler-side context-switch flow is described in [Context Switching](../../scheduler/context-switching.md).

## PendSV Handler

`PendSV_Handler` is implemented in ARM assembly.

It uses `PSP` to access thread stacks and saves the context not preserved automatically by Cortex-M hardware. Floating-point registers `S16`–`S31` are saved only when `EXC_RETURN` indicates an active floating-point frame.

The saved stack pointer is written to the current thread control block. The handler then loads the stack pointer of `OS_Next`, restores its context and updates `OS_Current`.

Before restoring a thread, the handler checks whether the saved stack pointer crossed the configured stack base.

The assembly implementation depends on two thread control block offsets:

- the saved stack pointer must be located at offset `0`,
- `stackBase` must be located at `OS_STACK_BASE_OFFSET`.

## Critical Sections

Kernel critical sections use the Cortex-M `BASEPRI` register.

`OS_Port_EnterCritical()` stores the previous `BASEPRI` value and sets it to `OS_BASEPRI_MASK`. Data and instruction synchronization barriers are executed before returning.

`OS_Port_ExitCritical()` restores the previous value, allowing nested critical sections to preserve the existing interrupt mask.

With the current configuration:

- `OS_NVIC_PRIO_BITS` is `4`,
- `OS_MAX_SYSCALL_INTERRUPT_PRIORITY` is `6`,
- `OS_BASEPRI_MASK` is the encoded priority threshold.

Interrupts with priorities allowed to call RTOS services are masked during kernel critical sections. Higher-urgency interrupts remain enabled but must not call RTOS functions.

On Cortex-M, a lower numeric priority value represents higher interrupt urgency.

## System Tick

`OS_Port_EnableTick()` enables the SysTick interrupt through the STM32L4 LL interface.

The function does not configure the SysTick frequency. Tick period must already be configured by the target before the scheduler starts.

## Priority Calculation

`OS_Port_CalculatePriorityIdx()` returns the index of the highest set bit in the ready-priority bitmap.

The implementation uses the Cortex-M `CLZ` instruction:

```c
return 31 - __CLZ(value);
```

The input value must be non-zero.

## Processor Operations

The port also provides small wrappers around Cortex-M instructions and registers:

- `OS_Port_WaitForInterrupt()` executes `WFI` for the idle thread,
- `OS_Port_DisableInterrupts()` disables interrupts globally,
- `OS_Port_Breakpoint()` executes `BKPT`,
- `OS_Port_InterruptProgramStatusRegister()` reads `IPSR` to detect interrupt context.

Global interrupt disable and breakpoint operations are used by assertion and stack-overflow handlers.