// demonstrates two threads with different priorities and delay periods
// toggling the same LED through the STM32 LL GPIO interface

#include "main.h"
#include "gpio.h"
#include "stm32l4xx_ll_gpio.h"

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
    LL_GPIO_TogglePin(GPIOA, LL_GPIO_PIN_5);
    OS_Delay(1000);
  }
}

static void blink_fast(void) {
  for (;;) {
    LL_GPIO_TogglePin(GPIOA, LL_GPIO_PIN_5);
    OS_Delay(250);
  }
}

int main(void)
{
  LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);

  NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);

  SystemClock_Config();
  MX_GPIO_Init();

  OS_Init();

  OS_Thread_Create(&blinkSlowThread, blink_slow, 1, blinkSlowStack, sizeof(blinkSlowStack));
  OS_Thread_Create(&blinkFastThread, blink_fast, 2, blinkFastStack, sizeof(blinkFastStack));

  OS_Start();

  while (1)
  {

  }
}