#include "scheduler.h"
#include "task.h"
#include "port.h"
#include <stdint.h>

#define TEST_STACK_SIZE        128
#define TEST_START_TICK        (UINT32_MAX - 10U)
#define TASK1_DELAY_TICKS      5U
#define TASK2_DELAY_TICKS      15U

typedef enum {
    TEST_RUNNING = 0,
    TEST_PASS,
    TEST_FAIL
} TestResult;

void OS_Test_SetTickCount(uint32_t tickCount);

static OSThread testTask1;
static OSThread testTask2;

_Alignas(8) static uint32_t testStack1[TEST_STACK_SIZE];
_Alignas(8) static uint32_t testStack2[TEST_STACK_SIZE];

volatile TestResult tickOverflowTestResult = TEST_RUNNING;

volatile uint32_t task1StartTick = 0;
volatile uint32_t task1EndTick = 0;
volatile uint32_t task1ElapsedTicks = 0;

volatile uint32_t task2StartTick = 0;
volatile uint32_t task2EndTick = 0;
volatile uint32_t task2ElapsedTicks = 0;

volatile uint32_t task1Done = 0;
volatile uint32_t task2Done = 0;

// add to the debugger watch window:

// tickOverflowTestResult
// task1StartTick
// task1EndTick
// task1ElapsedTicks
// task2StartTick
// task2EndTick
// task2ElapsedTicks
// task1Done
// task2Done

static void TickBeforeOverflowTask(void) {
    task1StartTick = OS_GetTickCount();

    OS_Delay(TASK1_DELAY_TICKS);

    task1EndTick = OS_GetTickCount();
    task1ElapsedTicks = task1EndTick - task1StartTick;

    // delay must finish before tick counter overflow
    if (task1EndTick < task1StartTick) {
        tickOverflowTestResult = TEST_FAIL;
        OS_Port_Breakpoint();

        for (;;) {

        }
    }

    task1Done = 1;

    for (;;) {
        OS_Delay(1000);
    }
}

static void TickAcrossOverflowTask(void) {
    task2StartTick = OS_GetTickCount();

    OS_Delay(TASK2_DELAY_TICKS);

    task2EndTick = OS_GetTickCount();
    task2ElapsedTicks = task2EndTick - task2StartTick;

    // delay must finish after tick counter overflow
    if (task2EndTick >= task2StartTick) {
        tickOverflowTestResult = TEST_FAIL;
        OS_Port_Breakpoint();

        for (;;) {

        }
    }

    if (task1Done == 0U) {
        tickOverflowTestResult = TEST_FAIL;
        OS_Port_Breakpoint();

        for (;;) {

        }
    }

    task2Done = 1;
    tickOverflowTestResult = TEST_PASS;

    OS_Port_Breakpoint();

    for (;;) {

    }
}

void OS_Test_TickOverflow_Run(void) {
    OS_Init();

    OS_Test_SetTickCount(TEST_START_TICK);

    OS_Thread_Create(&testTask1, TickBeforeOverflowTask, 2, testStack1, sizeof(testStack1));
    OS_Thread_Create(&testTask2, TickAcrossOverflowTask, 1, testStack2, sizeof(testStack2));

    OS_Start();

    for (;;) {

    }
}