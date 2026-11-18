
// *********************************************************************
// Tests verify semaphore blocking, priority-based waiter selection,
// FIFO order for equal-priority waiters, and counting semaphore limits
// *********************************************************************

#include "unity.h"
#include "semaphore.h"
#include "scheduler.h"
#include "task.h"
#include <stdint.h>

#define TEST_STACK_SIZE 128

static OS_Semaphore_t semaphore;

static OSThread thread1;
static OSThread thread2;
static OSThread thread3;
static OSThread giverThread;

static uint32_t stack1[TEST_STACK_SIZE];
static uint32_t stack2[TEST_STACK_SIZE];
static uint32_t stack3[TEST_STACK_SIZE];
static uint32_t giverStack[TEST_STACK_SIZE];

static void DummyTask(void) {
    for (;;) {}
}

static void init_semaphore_test(void) {
    OS_Init();

    OS_Thread_Create(&thread1, DummyTask, 1, stack1, sizeof(stack1));
    OS_Thread_Create(&thread2, DummyTask, 2, stack2, sizeof(stack2));
    OS_Thread_Create(&thread3, DummyTask, 3, stack3, sizeof(stack3));
    OS_Thread_Create(&giverThread, DummyTask, 1, giverStack, sizeof(giverStack));

    OS_SemaphoreBin_Init(&semaphore);
}

void test_semaphore_take_should_block_thread_when_count_is_zero(void) {
    init_semaphore_test();

    OS_Current = &giverThread;
    OS_Semaphore_Take(&semaphore);

    TEST_ASSERT_EQUAL_UINT8(0, semaphore.count);

    OS_Current = &thread2;
    OS_Semaphore_Take(&semaphore);

    TEST_ASSERT_EQUAL(OS_THREAD_BLOCKED, thread2.state);
    TEST_ASSERT_EQUAL_UINT32(1, semaphore.waitList.numberOfItems);
    TEST_ASSERT_EQUAL_PTR(&thread2, semaphore.waitList.endNode.next->owner);
    TEST_ASSERT_EQUAL_PTR(&semaphore.waitList, thread2.stateNode.container);
}

void test_semaphore_give_should_wake_highest_priority_waiter_without_incrementing_count(void) {
    init_semaphore_test();

    OS_Current = &giverThread;
    OS_Semaphore_Take(&semaphore);

    OS_Current = &thread1;
    OS_Semaphore_Take(&semaphore);

    OS_Current = &thread3;
    OS_Semaphore_Take(&semaphore);

    TEST_ASSERT_EQUAL_UINT32(2, semaphore.waitList.numberOfItems);

    OS_Current = &giverThread;
    OS_Semaphore_Give(&semaphore);

    TEST_ASSERT_EQUAL_UINT8(0, semaphore.count);
    TEST_ASSERT_EQUAL_UINT32(1, semaphore.waitList.numberOfItems);

    TEST_ASSERT_EQUAL(OS_THREAD_READY, thread3.state);
    TEST_ASSERT_NOT_EQUAL(&semaphore.waitList, thread3.stateNode.container);

    TEST_ASSERT_EQUAL(OS_THREAD_BLOCKED, thread1.state);
    TEST_ASSERT_EQUAL_PTR(&thread1, semaphore.waitList.endNode.next->owner);
}

void test_semaphore_equal_priority_waiters_should_be_woken_in_fifo_order(void) {
    OS_Init();

    OS_Thread_Create(&thread1, DummyTask, 2, stack1, sizeof(stack1));
    OS_Thread_Create(&thread2, DummyTask, 2, stack2, sizeof(stack2));
    OS_Thread_Create(&giverThread, DummyTask, 1, giverStack, sizeof(giverStack));

    OS_SemaphoreBin_Init(&semaphore);

    OS_Current = &giverThread;
    OS_Semaphore_Take(&semaphore);

    OS_Current = &thread1;
    OS_Semaphore_Take(&semaphore);

    OS_Current = &thread2;
    OS_Semaphore_Take(&semaphore);

    TEST_ASSERT_EQUAL_UINT32(2, semaphore.waitList.numberOfItems);
    TEST_ASSERT_EQUAL_PTR(&thread1, semaphore.waitList.endNode.next->owner);
    TEST_ASSERT_EQUAL_PTR(&thread2, semaphore.waitList.endNode.next->next->owner);

    OS_Current = &giverThread;
    OS_Semaphore_Give(&semaphore);

    TEST_ASSERT_EQUAL(OS_THREAD_READY, thread1.state);
    TEST_ASSERT_EQUAL(OS_THREAD_BLOCKED, thread2.state);

    TEST_ASSERT_EQUAL_UINT32(1, semaphore.waitList.numberOfItems);
    TEST_ASSERT_EQUAL_PTR(&thread2, semaphore.waitList.endNode.next->owner);
}

void test_counting_semaphore_should_not_exceed_max_count(void) {
    OS_Init();

    OS_Thread_Create(&thread1, DummyTask, 1, stack1, sizeof(stack1));

    OS_SemaphoreCount_Init(&semaphore, 3);

    OS_Current = &thread1;

    OS_Semaphore_Take(&semaphore);
    OS_Semaphore_Take(&semaphore);

    TEST_ASSERT_EQUAL_UINT8(1, semaphore.count);

    OS_Semaphore_Give(&semaphore);
    OS_Semaphore_Give(&semaphore);

    TEST_ASSERT_EQUAL_UINT8(3, semaphore.count);

    OS_Semaphore_Give(&semaphore);

    TEST_ASSERT_EQUAL_UINT8(3, semaphore.count);
}