#include "scheduler.h"
#include "task.h"
#include "port.h"
#include <stdint.h>

#define TEST_STACK_SIZE    128
#define TEST_ITERATIONS    10

#define TASK1_FPU_VALUE    0x3F800000U
#define TASK2_FPU_VALUE    0x40000000U

typedef enum {
    TEST_RUNNING = 0,
    TEST_PASS,
    TEST_FAIL
} TestResult;

static OSThread testTask1;
static OSThread testTask2;

_Alignas(8) static uint32_t testStack1[TEST_STACK_SIZE];
_Alignas(8) static uint32_t testStack2[TEST_STACK_SIZE];

volatile TestResult fpuTestResult = TEST_RUNNING;

volatile uint32_t task1Value = 0;
volatile uint32_t task2Value = 0;

volatile uint32_t task1Iterations = 0;
volatile uint32_t task2Iterations = 0;

// add fpuTestResult, task1Value, task2Value, task1Iterations and task2Iterations to the debugger watch window

static inline __attribute__((always_inline)) void WriteS16(uint32_t value) {
    __asm volatile ("vmov s16, %0" :: "r"(value));
}

static inline __attribute__((always_inline)) uint32_t ReadS16(void) {
    uint32_t value;
    __asm volatile ("vmov %0, s16" : "=r"(value));

    return value;
}

static void FPUTestTask1(void) {
    for (uint32_t i = 0; i < TEST_ITERATIONS; i++) {
        WriteS16(TASK1_FPU_VALUE);

        OS_Delay(1);

        task1Value = ReadS16();

        if (task1Value != TASK1_FPU_VALUE) {
            fpuTestResult = TEST_FAIL;
            OS_Port_Breakpoint();

            for (;;) {}
        }

        task1Iterations++;
    }

    for (;;) {
        OS_Delay(1000);
    }
}

static void FPUTestTask2(void) {
    for (uint32_t i = 0; i < TEST_ITERATIONS; i++) {
        WriteS16(TASK2_FPU_VALUE);

        OS_Delay(1);

        task2Value = ReadS16();

        if (task2Value != TASK2_FPU_VALUE) {
            fpuTestResult = TEST_FAIL;
            OS_Port_Breakpoint();

            for (;;) {}
        }

        task2Iterations++;
    }

    while (task1Iterations < TEST_ITERATIONS) {
        OS_Delay(1);
    }

    fpuTestResult = TEST_PASS;
    OS_Port_Breakpoint();

    for (;;) {}
}

void OS_Test_FPU_Run(void) {
    OS_Init();

    OS_Thread_Create(&testTask1, FPUTestTask1, 1, testStack1, sizeof(testStack1));
    OS_Thread_Create(&testTask2, FPUTestTask2, 1, testStack2, sizeof(testStack2));

    OS_Start();

    for (;;) {}
}