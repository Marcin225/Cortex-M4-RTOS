// demonstrates producer-consumer synchronization with a binary semaphore
// the producer gives a token every second, allowing the consumer to toggle the LED

#include "main.h"
#include "gpio.h"
#include "stm32l4xx_ll_gpio.h"

#include <stdint.h>
#include "task.h"
#include "scheduler.h"
#include "semaphore.h"

#define TASK_STACK_SIZE 256

static OS_Semaphore_t ledSemaphore;

void SystemClock_Config(void);

_Alignas(8)
static uint32_t producerStack[TASK_STACK_SIZE];
_Alignas(8)
static uint32_t consumerStack[TASK_STACK_SIZE];

static OSThread producerThread;
static OSThread consumerThread;

static void producer_task(void) {
  for (;;) {
    OS_Delay(1000);
    OS_Semaphore_Give(&ledSemaphore);
  }
}

static void consumer_task(void) {
  for (;;) {
    OS_Semaphore_Take(&ledSemaphore);
    LL_GPIO_TogglePin(GPIOA, LL_GPIO_PIN_5);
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

  OS_SemaphoreBin_Init(&ledSemaphore); // starts with one available token

  OS_Thread_Create(&producerThread, producer_task, 1, producerStack, sizeof(producerStack));
  OS_Thread_Create(&consumerThread, consumer_task, 2, consumerStack, sizeof(consumerStack));

  OS_Start();

  while (1)
  {

  }
}