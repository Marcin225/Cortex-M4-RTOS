# Assertions

The kernel uses `OS_ASSERT()` to detect invalid arguments, incorrect API usage and corrupted internal state.

Assertions are active in the current configuration and are not removed automatically in release builds.

## Common Assertion Causes

An assertion may be triggered by:

- passing a null pointer to an RTOS function,
- using an invalid thread priority,
- providing a zero stack, queue or semaphore size,
- calling a thread-only function from an interrupt handler,
- calling an ISR-only function from thread context,
- attempting to take the same non-recursive mutex twice,
- detecting possible thread stack corruption.

An assertion indicates a programming or configuration error. It is not a recoverable runtime status.

## Failure Behavior

When an assertion fails, `OS_AssertFailed()`:

1. disables interrupts,
2. executes a debugger breakpoint,
3. stops execution in an infinite loop.

The assertion macro passes the source file and line number to the handler. The current handler does not store or log this information permanently.

With a debugger attached, execution stops at the breakpoint and the call stack can be inspected. Without an active debugger, the breakpoint instruction may cause a processor fault depending on the target debug configuration.

## Debugging an Assertion

When an assertion is reached:

- inspect the call stack to find the RTOS function that failed,
- check arguments passed to that function,
- verify whether the function was called from thread or interrupt context,
- inspect thread and kernel object initialization,
- check the affected thread stack for possible overflow.

Execution should not be continued without identifying the failed condition because kernel state may no longer be valid.