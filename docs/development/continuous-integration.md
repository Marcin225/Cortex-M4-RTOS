# Continuous Integration

Continuous integration is implemented with GitHub Actions in:

```text
.github/workflows/ci.yml
```

The workflow runs after every push and for every pull request.

## Unit Test Job

CI contains one job named `Unit Tests`, running on the latest Ubuntu environment.

The job performs the following steps:

1. checks out the repository,
2. installs Ninja,
3. configures the host test build,
4. compiles the unit test executable,
5. runs the test suite with CTest.

Tests are configured with:

```bash
cmake -S tests -B build-tests -G Ninja
```

The executable is built with:

```bash
cmake --build build-tests
```

CTest runs it with:

```bash
ctest --test-dir build-tests --output-on-failure
```

`--output-on-failure` keeps successful CI output short while printing Unity results when a test fails.

Any configuration, compilation or test failure causes the job to fail.

## Scope

CI runs only host-side unit tests.

Target tests and the stress test require an STM32L476, real Cortex-M4 exceptions and an ST-Link debugging session, so they are run separately on target hardware.

The unit test environment and covered kernel components are described in [Unit Tests](testing/unit-tests.md).