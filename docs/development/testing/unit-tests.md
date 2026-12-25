# Unit Tests

Unit tests run on the development host and verify platform-independent kernel behavior without executing code on the STM32L476.

The test suite uses the Unity test framework and builds through a separate CMake configuration located in `tests/`.

## Test Structure

```text
tests/
├── CMakeLists.txt
├── unit/
│   ├── test_main.c
│   ├── test_list.c
│   ├── test_tick_overflow.c
│   ├── test_scheduler.c
│   ├── test_semaphore.c
│   ├── test_queue.c
│   └── test_mutex.c
└── support/
    ├── port_stub.c
    └── rtos_assert_stub.c
```

`test_main.c` registers and runs all Unity test functions. Each remaining file covers one kernel component or a closely related group of behaviors.

## Test Environment

The host test executable contains the platform-independent kernel modules required by the tests.

The Cortex-M4 port, PendSV handler and target assertion implementation are replaced with code from `tests/support/`.

The build defines `OS_TEST`, which enables test-only access to internal tick and delayed-list state.

Unity is downloaded automatically through CMake `FetchContent` during configuration.

## Test Support

### Port Stub

`port_stub.c` replaces processor-specific operations that cannot run on the host.

It provides:

- initial stack pointer calculation,
- no-op critical sections,
- no-op context-switch requests,
- no-op interrupt and breakpoint operations,
- a host implementation of highest-priority bit selection,
- thread-context reporting through the IPSR stub.

The stub allows kernel state transitions to be tested without Cortex-M registers or exceptions.

### Assertion Stub

`rtos_assert_stub.c` replaces the target assertion handler with `abort()`.

An assertion failure therefore terminates the test process and causes the test run to fail instead of executing a breakpoint and infinite loop.

## Test Coverage

| Test file | Covered behavior |
| :--- | :--- |
| `test_list.c` | Empty-list initialization, sentinel connections, insertion at the end, ordering by tick value, placement of equal-tick elements, removal from different positions and `currentNode` adjustment. |
| `test_tick_overflow.c` | Normal tick increment, reaching `UINT32_MAX` without an early list swap, counter wrap to zero and delayed-list pointer exchange. |
| `test_scheduler.c` | Selection of the highest-priority ready thread, exclusion of lower priorities while a higher priority remains ready, rotation between equal-priority threads and delayed-thread wake timing. |
| `test_semaphore.c` | Blocking when no token is available, waking the highest-priority waiter, preserving insertion order between equal-priority waiters, direct token handoff and maximum token count enforcement. |
| `test_queue.c` | Preservation of item insertion order after circular-buffer wraparound and waking only the highest-priority blocked reader or writer. |
| `test_mutex.c` | Priority inheritance, waiter blocking, ownership transfer to the highest-priority waiter, reordering a blocked owner after a priority change and restoring base priority after releasing the last held mutex. |

Queue blocking paths are covered by the target [Stress Test](stress-test.md).

## Building and Running

From the repository root, configure the test build:

```bash
cmake -S tests -B build-tests
```

Build the Debug configuration:

```bash
cmake --build build-tests --config Debug
```

Run the complete test suite with verbose output:

```bash
ctest --test-dir build-tests -C Debug -V
```

Verbose mode displays the output produced by Unity, including individual test names and their results.

CTest contains one test entry named `rtos`. This executable runs all registered Unity test cases.

## Expected Result

A successful test run ends with output similar to:

```text
29 Tests 0 Failures 0 Ignored
OK

1/1 Test #1: rtos ............................. Passed

100% tests passed, 0 tests failed out of 1
```

Unity reports the result of individual test cases, while CTest reports the complete `rtos` executable as one test.

## Adding a Unit Test

To add another test:

1. create or update a source file in `tests/unit/`,
2. declare the test function in `test_main.c`,
3. register it with `RUN_TEST()`,
4. add a new source file to `tests/CMakeLists.txt`.

Test functions should initialize all required kernel state before exercising the behavior under test.

## Scope

Host unit tests verify kernel algorithms and state transitions. They do not verify:

- PendSV context switching,
- Cortex-M register handling,
- real interrupt masking,
- FPU context preservation,
- SysTick timing on hardware,
- behavior under concurrent interrupt and thread execution.

Hardware-dependent behavior is covered by [Target Tests](target-tests.md) and the [Stress Test](stress-test.md).