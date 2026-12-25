// demonstrates data transfer and synchronization through a queue
// the producer sends a blink count, and the consumer executes the requested LED pattern

#include "main.h"
#include "gpio.h"
#include "stm32l4xx_ll_gpio.h"

#include <stdint.h>
#include "task.h"
#include "scheduler.h"
#include "queue.h"

#define TASK_STACK_SIZE 256
#define QUEUE_LENGTH    4

static OS_Queue_t ledQueue;
static uint32_t ledQueueBuffer[QUEUE_LENGTH];

void SystemClock_Config(void);

_Alignas(8)
static uint32_t producerStack[TASK_STACK_SIZE];
_Alignas(8)
static uint32_t consumerStack[TASK_STACK_SIZE];

static OSThread producerThread;
static OSThread consumerThread;

static void producer_task(void) {
  uint32_t blinkCount = 1;

  for (;;) {
    OS_Queue_PutItem(&ledQueue, &blinkCount);
    blinkCount++;

    if (blinkCount > 3) {
      blinkCount = 1;
    }

    OS_Delay(2500);
  }
}

static void consumer_task(void) {
  uint32_t count = 0;

  for (;;) {
    OS_Queue_GetItem(&ledQueue, &count);

    for (int i = 0; i < count; i++) {
      LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_5);
      OS_Delay(100);
      LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_5);
      OS_Delay(100);
    }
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

  OS_Queue_Init(&ledQueue, ledQueueBuffer, QUEUE_LENGTH, sizeof(uint32_t));

  OS_Thread_Create(&producerThread, producer_task, 1, producerStack, sizeof(producerStack));
  OS_Thread_Create(&consumerThread, consumer_task, 2, consumerStack, sizeof(consumerStack));

  OS_Start();

  while (1)
  {

  }
}