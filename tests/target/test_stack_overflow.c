#include "scheduler.h"
#include "task.h"
#include "port.h"
#include <stdint.h>

#define TEST_STACK_SIZE       32
#define TEST_STACK_GUARD      64

static OSThread testTask;

_Alignas(8) static uint32_t testStackMemory[TEST_STACK_GUARD + TEST_STACK_SIZE];

static void StackOverflowTestTask(void) {
    volatile uint32_t overflowBuffer[48];

    for (uint32_t i = 0; i < 48; i++) {
        overflowBuffer[i] = i;
    }

    // request PendSV directly to test the SP < stackBase check
    OS_Port_RequestContextSwitch();

    for (;;) {}
}

void OS_Test_StackOverflow_Run(void) {
    OS_Init();

    OS_Thread_Create(&testTask, StackOverflowTestTask, 1,
                     &testStackMemory[TEST_STACK_GUARD], TEST_STACK_SIZE * sizeof(uint32_t));

    OS_Start();

    for (;;) {
        
    }
}