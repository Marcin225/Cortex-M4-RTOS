
// *********************************************************************
// Tests verify simplified priority inheritance, direct mutex ownership
// handoff, priority updates for blocked owners, and priority restoration
// after releasing the last held mutex
// *********************************************************************

#include "unity.h"
#include "mutex.h"
#include "semaphore.h"
#include "scheduler.h"
#include "task.h"
#include <stdint.h>

#define TEST_STACK_SIZE 128

static OS_Mutex_t mutex1;
static OS_Mutex_t mutex2;
static OS_Semaphore_t semaphore;

static OSThread lowThread;
static OSThread mediumThread;
static OSThread highThread;

static uint32_t lowStack[TEST_STACK_SIZE];
static uint32_t mediumStack[TEST_STACK_SIZE];
static uint32_t highStack[TEST_STACK_SIZE];

static void DummyTask(void) {
    for (;;) {}
}

static void init_mutex_test(void) {
    OS_Init();

    OS_Thread_Create(&lowThread, DummyTask, 1, lowStack, sizeof(lowStack));
    OS_Thread_Create(&mediumThread, DummyTask, 2, mediumStack, sizeof(mediumStack));
    OS_Thread_Create(&highThread, DummyTask, 3, highStack, sizeof(highStack));

    OS_Mutex_Init(&mutex1);
    OS_Mutex_Init(&mutex2);
}

void test_mutex_take_should_apply_priority_inheritance_and_block_waiter(void) {
    init_mutex_test();

    OS_Current = &lowThread;
    OS_Mutex_Take(&mutex1);

    OS_Current = &highThread;
    OS_Mutex_Take(&mutex1);

    TEST_ASSERT_EQUAL_PTR(&lowThread, mutex1.owner);

    TEST_ASSERT_EQUAL_UINT8(3, lowThread.priority);
    TEST_ASSERT_EQUAL_UINT8(1, lowThread.basePriority);

    TEST_ASSERT_EQUAL(OS_THREAD_BLOCKED, highThread.state);
    TEST_ASSERT_EQUAL_PTR(&mutex1.waitList, highThread.stateNode.container);
    TEST_ASSERT_EQUAL_PTR(&highThread, mutex1.waitList.endNode.next->owner);
}

void test_mutex_give_should_handoff_to_highest_priority_waiter_and_restore_owner_priority(void) {
    init_mutex_test();

    OS_Current = &lowThread;
    OS_Mutex_Take(&mutex1);

    OS_Current = &mediumThread;
    OS_Mutex_Take(&mutex1);

    OS_Current = &highThread;
    OS_Mutex_Take(&mutex1);

    TEST_ASSERT_EQUAL_UINT8(3, lowThread.priority);

    OS_Current = &lowThread;
    OS_Mutex_Give(&mutex1);

    TEST_ASSERT_EQUAL_PTR(&highThread, mutex1.owner);
    TEST_ASSERT_EQUAL_UINT8(1, lowThread.priority);

    TEST_ASSERT_EQUAL_UINT8(0, lowThread.mutexesHeldCtr);
    TEST_ASSERT_EQUAL_UINT8(1, highThread.mutexesHeldCtr);

    TEST_ASSERT_EQUAL(OS_THREAD_READY, highThread.state);
    TEST_ASSERT_EQUAL(OS_THREAD_BLOCKED, mediumThread.state);

    TEST_ASSERT_EQUAL_UINT32(1, mutex1.waitList.numberOfItems);
    TEST_ASSERT_EQUAL_PTR(&mediumThread, mutex1.waitList.endNode.next->owner);
}

void test_mutex_priority_inheritance_should_reorder_blocked_owner_wait_list(void) {
    init_mutex_test();
    OS_SemaphoreBin_Init(&semaphore);

    OS_Current = &mediumThread;
    OS_Semaphore_Take(&semaphore);

    OS_Current = &lowThread;
    OS_Mutex_Take(&mutex1);
    OS_Semaphore_Take(&semaphore);

    TEST_ASSERT_EQUAL(OS_THREAD_BLOCKED, lowThread.state);
    TEST_ASSERT_EQUAL_PTR(&semaphore.waitList, lowThread.stateNode.container);

    OS_Current = &highThread;
    OS_Mutex_Take(&mutex1);

    TEST_ASSERT_EQUAL_UINT8(3, lowThread.priority);
    TEST_ASSERT_EQUAL_PTR(&semaphore.waitList, lowThread.stateNode.container);
    TEST_ASSERT_EQUAL_PTR(&lowThread, semaphore.waitList.endNode.next->owner);
}

void test_mutex_should_restore_base_priority_only_after_last_mutex_is_released(void) {
    init_mutex_test();

    OS_Current = &lowThread;

    OS_Mutex_Take(&mutex1);
    OS_Mutex_Take(&mutex2);

    TEST_ASSERT_EQUAL_UINT8(2, lowThread.mutexesHeldCtr);

    OS_Current = &highThread;
    OS_Mutex_Take(&mutex1);

    TEST_ASSERT_EQUAL_UINT8(3, lowThread.priority);

    OS_Current = &lowThread;
    OS_Mutex_Give(&mutex1);

    TEST_ASSERT_EQUAL_UINT8(1, lowThread.mutexesHeldCtr);
    TEST_ASSERT_EQUAL_UINT8(3, lowThread.priority);

    OS_Mutex_Give(&mutex2);

    TEST_ASSERT_EQUAL_UINT8(0, lowThread.mutexesHeldCtr);
    TEST_ASSERT_EQUAL_UINT8(1, lowThread.priority);
}