# Documentation

The documentation is divided into three sections based on its intended purpose.

## User Guide

[User documentation](user/user-guide.md) explains how to integrate and use the RTOS in an application.

It covers:

- target integration and configuration,
- kernel initialization,
- thread creation and delays,
- mutexes, semaphores and queues,
- assertions and stack monitoring.

## Examples

Example application files showing how to use threads, delays, mutexes, semaphores and queues are available in [examples/](../examples/README.md).

## Internals

[Internal documentation](internals/architecture/system-architecture.md) describes how the RTOS is implemented.

It covers:

- system architecture,
- scheduling and time management,
- context switching,
- processor ports,
- synchronization and communication internals,
- memory management,
- design decisions and current limitations.

## Development

Development documentation describes how the project is built and verified.

- [Building](development/building.md) – configuring and building the target firmware.
- [Testing](development/testing/overview.md) – unit tests, target tests and the stress test.
- [Continuous Integration](development/continuous-integration.md) – automated unit testing with GitHub Actions.