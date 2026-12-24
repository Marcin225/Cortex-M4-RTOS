# Integration

The current Cortex-M4 port targets the STM32L476 and uses CMSIS interfaces, STM32L4 LL functions and GNU ARM assembly. Adapting it to another Cortex-M4 platform may require replacing target-specific headers and LL operations.

## Adding the RTOS

Copy the complete `RTOS/` directory into the target project.

Configure the build system to:

- compile C sources from `RTOS/kernel/`,
- compile `port.c` and `portasm.s` from `RTOS/port/cortex_m4/`,
- add `RTOS/include/` and `RTOS/port/cortex_m4/` to the include paths.

These sources and include paths may be added through CMake, another build system or directly through an IDE project.

`portasm.s` uses configuration values from `rtos_config.h` and requires assembly preprocessing. If the selected build environment does not enable it automatically, preprocessing must be configured for this file.

## Compiler Requirements

Kernel sources require C11 support.

The port must be compiled for Cortex-M4 in Thumb mode with the STM32L476 FPU configuration and a floating-point ABI consistent with the remaining firmware. Most IDE and project generators (such as STM32CubeMX) configure these flags automatically.

Although FPU context is saved and restored only for threads that use floating-point operations, `portasm.s` contains VFP instructions unconditionally and must still be assembled with FPU support enabled.

## STM32CubeMX Configuration

Configure the NVIC to use four preemption-priority bits:

```c
NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);
```

This configuration must be applied before `OS_Init()`.

SysTick and PendSV priorities are configured by the port during kernel initialization and should not be overwritten afterward.

The RTOS provides its own assembly implementation of:

```text
PendSV_Handler
```

Disable generation of the PendSV interrupt handler in STM32CubeMX. The generated `stm32l4xx_it.c` file must not contain another `PendSV_Handler()` definition.

## SysTick Integration

SysTick is used as the RTOS time base. The current target configures a 1 ms tick.

`OS_Port_EnableTick()` enables the SysTick interrupt but does not configure its counter or reload value. SysTick timing must be configured before `OS_Start()`.

Add the required headers inside the user include section of `stm32l4xx_it.c`:

```c
/* USER CODE BEGIN Includes */
#include "port.h"
#include "scheduler.h"
/* USER CODE END Includes */
```

Add kernel tick processing inside the generated SysTick handler:

```c
void SysTick_Handler(void)
{
  /* USER CODE BEGIN SysTick_IRQn 0 */
  uint32_t criticalStatus = OS_Port_EnterCritical();

  OS_IncrementTick();
  OS_Scheduler_RequestContextSwitch();

  OS_Port_ExitCritical(criticalStatus);
  /* USER CODE END SysTick_IRQn 0 */
}
```

## HAL Projects

When integrating the RTOS into a HAL-based project, configure the HAL time base to use a hardware timer instead of SysTick. SysTick must remain available for the RTOS tick and scheduler processing.

## Application Startup

After target integration is complete, initialize the kernel, create required objects and threads, and start the scheduler.

The required order is described in [Kernel Initialization](initialization.md).