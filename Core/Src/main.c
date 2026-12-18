/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stm32l4xx_ll_gpio.h"
#include <stdint.h>
#include "port.h"
#include "task.h"
#include "scheduler.h"

#include "mutex.h"
#include "rtos_assert.h"

#ifdef OS_TARGET_TESTS
#include "target_tests.h"
#endif
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define TASK_STACK_SIZE 256
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

void BusyWait(volatile uint32_t iterations) {
  while (iterations > 0) {
      iterations--;
  }
}

OS_Mutex_t testMutex;

__attribute__((aligned(8)))
uint32_t task_1_stack[TASK_STACK_SIZE];

OSThread thread1;

__attribute__((used, noinline))
void blink_LED_slow() {
  OS_Mutex_Take(&testMutex);

  LL_GPIO_SetOutputPin(GPIOA, LL_GPIO_PIN_5);

  BusyWait(2000000);

  LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_5);

  OS_Mutex_Give(&testMutex);

  for (;;) {
      OS_Delay(1000);
  }
}

__attribute__((aligned(8)))
uint32_t task_medium_stack[TASK_STACK_SIZE];

OSThread threadmedium;

__attribute__((used, noinline))
void blink_medium_fast() {

  OS_Delay(5);

  OS_Mutex_Take(&testMutex);

  LL_GPIO_SetOutputPin(GPIOC, LL_GPIO_PIN_9);
  BusyWait(200000);
  LL_GPIO_ResetOutputPin(GPIOC, LL_GPIO_PIN_9);

  OS_Mutex_Give(&testMutex);

  for (;;) {
      OS_Delay(1000);
  }
}



__attribute__((aligned(8)))
uint32_t task_2_stack[TASK_STACK_SIZE];

OSThread thread2;

__attribute__((used, noinline))
void blink_LED_fast() {
  OS_Delay(10);

  OS_Mutex_Take(&testMutex);

  LL_GPIO_SetOutputPin(GPIOC, LL_GPIO_PIN_8);
  BusyWait(200000);
  LL_GPIO_ResetOutputPin(GPIOC, LL_GPIO_PIN_8);

  OS_Mutex_Give(&testMutex);

  for (;;) {
      OS_Delay(1000);
  }
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);

  /* System interrupt init*/
  NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);

  /* SysTick_IRQn interrupt configuration */
  NVIC_SetPriority(SysTick_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(),15, 0));  // OS_Init sets SysTick interrupt priority

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART2_UART_Init();
  MX_TIM6_Init();
  /* USER CODE BEGIN 2 */

  #ifdef OS_TARGET_TESTS
  OS_TargetTests_Run();
  #endif

  OS_Mutex_Init(&testMutex);

  LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_5);

  OS_Init();

  OS_Thread_Create(&threadmedium, &blink_medium_fast, 2, task_medium_stack, sizeof(task_medium_stack));
  OS_Thread_Create(&thread1, &blink_LED_slow, 1, task_1_stack, sizeof(task_1_stack));
  OS_Thread_Create(&thread2, &blink_LED_fast, 3, task_2_stack, sizeof(task_2_stack));

  OS_Start();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  LL_FLASH_SetLatency(LL_FLASH_LATENCY_4);
  while(LL_FLASH_GetLatency()!= LL_FLASH_LATENCY_4)
  {
  }
  LL_PWR_SetRegulVoltageScaling(LL_PWR_REGU_VOLTAGE_SCALE1);
  while (LL_PWR_IsActiveFlag_VOS() != 0)
  {
  }
  LL_RCC_HSI_Enable();

   /* Wait till HSI is ready */
  while(LL_RCC_HSI_IsReady() != 1)
  {

  }
  LL_RCC_HSI_SetCalibTrimming(16);
  LL_RCC_PLL_ConfigDomain_SYS(LL_RCC_PLLSOURCE_HSI, LL_RCC_PLLM_DIV_1, 10, LL_RCC_PLLR_DIV_2);
  LL_RCC_PLL_EnableDomain_SYS();
  LL_RCC_PLL_Enable();

   /* Wait till PLL is ready */
  while(LL_RCC_PLL_IsReady() != 1)
  {

  }
  LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_PLL);

   /* Wait till System clock is ready */
  while(LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_PLL)
  {

  }
  LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
  LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);
  LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_1);

  LL_Init1msTick(80000000);

  LL_SetSystemCoreClock(80000000);
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
