# Thread Delays

`OS_Delay()` suspends the currently executing thread for a selected number of system ticks.

Unlike a busy-wait loop, a delayed thread does not occupy the processor. Other ready threads can execute until its delay expires.

## Using a Delay

The function accepts a delay expressed in ticks:

```c
void OS_Delay(uint32_t tickCount);
```

For example:

```c
static void ExampleThreadEntry(void)
{
    for (;;) {
        /* Thread work */

        OS_Delay(100);
    }
}
```

With the current 1 ms system tick, `OS_Delay(100)` delays the thread for approximately 100 ms.

Tick duration depends on target configuration. See [Configuration](../getting-started/configuration.md) for the current timing setup.

## Delay Behavior

The delay is measured from the tick at which `OS_Delay()` is called.

After the requested time has passed, the thread becomes ready again. It may not start executing immediately if a higher-priority thread is ready.

`OS_Delay()` uses a relative delay. In a periodic loop, time spent performing work is added to the delay:

```text
iteration period = execution time + delay
```

The current API does not provide an absolute periodic wake time.

## Usage Requirements

`OS_Delay()` is available only from thread context after the scheduler has started. It must not be called from an interrupt handler.

Tick counter overflow is handled internally and does not require special handling by the application.