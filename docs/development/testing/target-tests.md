# Target Tests

Target tests run on the STM32L476 and verify behavior that depends on the Cortex-M4 port, real interrupts and processor context switching.

Unlike host unit tests, target tests use the actual SysTick and PendSV handlers, thread stacks, exception frames and FPU context.

## Test Structure

```text
tests/target/
├── target_tests.h
├── target_test_runner.c
├── test_delay.c
├── test_fpu.c
├── test_stack_overflow.c
├── test_tick_overflow.c
└── stress_test.c
```

Defining `OS_TARGET_TESTS` adds these sources to the target firmware and calls `OS_TargetTests_Run()` during application startup. `OS_TargetTests_Run()` is implemented in `tests/target/target_test_runner.c`.

## Selecting a Test

Each target test starts its own kernel instance and does not return after calling `OS_Start()`. Tests must therefore be executed individually.

The active test is selected in `OS_TargetTests_Run()`:

```c
void OS_TargetTests_Run(void)
{
    OS_Test_Delay_Run();

    // OS_Test_FPU_Run();
    // OS_Test_StackOverflow_Run();
    // OS_Test_TickOverflow_Run();
    // OS_Test_Stress_Run();
}
```

Only one test should be enabled for a single run.

## Test Coverage

| Test | Covered behavior |
| :--- | :--- |
| Delay test | Verifies that `OS_Delay()` suspends a thread for at least the requested number of real SysTick periods. |
| FPU test | Verifies that register `S16` retains a separate value for each thread across repeated context switches. |
| Stack overflow test | Forces a thread stack beyond its configured boundary and verifies detection during PendSV context saving. |
| Tick overflow test | Verifies that threads continue to wake and execute correctly when the 32-bit tick counter overflows. |

The stress test is documented separately in [Stress Test](stress-test.md).

## Test Results

Delay, FPU and tick-overflow tests expose volatile result variables with one of the following values:

- `TEST_RUNNING`,
- `TEST_PASS`,
- `TEST_FAIL`.

Add the result variables listed in each test source file to the debugger watch window.

A completed test executes `OS_Port_Breakpoint()`. When the debugger stops:

- `TEST_PASS` indicates successful completion,
- `TEST_FAIL` indicates a failed condition,
- `TEST_RUNNING` indicates that the test did not finish.

The stack overflow test does not use a result variable. It passes when execution reaches `OS_StackOverflowHandler()` and stops at its breakpoint.

## Building

Configure a separate target-test build from the repository root:

```bat
cmake -S . -B build-target-tests -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/gcc-arm-none-eabi.cmake -DOS_TARGET_TESTS=ON
```

Build the firmware:

```bat
cmake --build build-target-tests
```

The resulting firmware image is:

```text
build-target-tests/Cortex-M4-RTOS.elf
```

## Running

Flash and debug the target-test ELF using the normal ST-Link workflow.

Start execution from `main()`. When `OS_TARGET_TESTS` is defined, `OS_TargetTests_Run()` starts the selected test before the normal application setup is reached.