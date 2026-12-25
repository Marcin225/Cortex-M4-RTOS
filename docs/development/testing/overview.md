# Testing Overview

RTOS verification combines host unit tests with tests executed on the STM32L476.

- [Unit Tests](unit-tests.md) verify kernel algorithms and state transitions without target hardware.
- [Target Tests](target-tests.md) verify Cortex-M4 behavior including SysTick, PendSV, FPU context preservation and stack overflow handling.
- [Stress Test](stress-test.md) verifies complete kernel operation under concurrent thread and interrupt load.

Host unit tests are also executed automatically through [Continuous Integration](../continuous-integration.md).