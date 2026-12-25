// demonstrates two threads using a mutex to control the same LED
// the mutex prevents their different blink patterns from overlapping

#include "main.h"
#include "gpio.h"
#include "stm32l4xx_ll_gpio.h"

#include <stdint.h>
#include "task.h"
#include "scheduler.h"
#include "mutex.h"

#define TASK_STACK_SIZE 256

static OS_Mutex_t ledMutex;

void SystemClock_Config(void);

_Alignas(8)
static uint32_t task1Stack[TASK_STACK_SIZE];
_Alignas(8)
static uint32_t task2Stack[TASK_STACK_SIZE];

static OSThread thread1;
static OSThread thread2;

static void blink_led(uint32_t count, uint32_t tickCount) {
  for (int i = 0; i < count; i++) {
    LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_5);
    OS_Delay(tickCount);
    LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_5);
    OS_Delay(tickCount);
  }
}

static void task1(void) {
  for (;;) {
    OS_Mutex_Take(&ledMutex);
    blink_led(3, 100);
    OS_Mutex_Give(&ledMutex);
    
    OS_Delay(500);
  }
}

static void task2(void) {
  for (;;) {
    OS_Mutex_Take(&ledMutex);
    blink_led(1, 1000);
    OS_Mutex_Give(&ledMutex);

    OS_Delay(500);
  }
}

int main(void)
{
  LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);

  NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);

  SystemClock_Config();
  MX_GPIO_Init();

  LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_5);

  OS_Init();

  OS_Mutex_Init(&ledMutex);

  OS_Thread_Create(&thread1, task1, 2, task1Stack, sizeof(task1Stack));
  OS_Thread_Create(&thread2, task2, 1, task2Stack, sizeof(task2Stack));

  OS_Start();

  while (1)
  {

  }
}