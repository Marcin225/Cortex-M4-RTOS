// demonstrates STM32 HAL integration with two threads toggling the same LED
// at different intervals using a manually configured 1 ms RTOS SysTick
// the HAL time base must use a hardware timer other than SysTick

#include "main.h"
#include "gpio.h"

#include <stdint.h>
#include "task.h"
#include "scheduler.h"

#define TASK_STACK_SIZE 256

void SystemClock_Config(void);

_Alignas(8)
static uint32_t blinkSlowStack[TASK_STACK_SIZE];
_Alignas(8)
static uint32_t blinkFastStack[TASK_STACK_SIZE];

static OSThread blinkSlowThread;
static OSThread blinkFastThread;

static void blink_slow(void) {
  for (;;) {
    HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);
    OS_Delay(1000);
  }
}

static void blink_fast(void) {
  for (;;) {
    HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);
    OS_Delay(250);
  }
}

int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();

  SysTick_Config(SystemCoreClock / 1000U);

  OS_Init();

  OS_Thread_Create(&blinkSlowThread, blink_slow, 1, blinkSlowStack, sizeof(blinkSlowStack));
  OS_Thread_Create(&blinkFastThread, blink_fast, 2, blinkFastStack, sizeof(blinkFastStack));

  OS_Start();

  while (1)
  {

  }
}