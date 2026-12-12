
// ************** Blocking queue paths are tested in the target stress test **************

// *********************************************************************
// Tests verify FIFO behavior across circular buffer wrap-around
// and priority-based wake-up of blocked readers and writers
// *********************************************************************

#include "unity.h"
#include "queue.h"
#include "scheduler.h"
#include "task.h"
#include "list.h"
#include <stdint.h>

#define TEST_STACK_SIZE 128

static OS_Queue_t queue;

static OSThread producer;
static OSThread consumer;
static OSThread thread1;
static OSThread thread2;
static OSThread thread3;

static uint32_t producerStack[TEST_STACK_SIZE];
static uint32_t consumerStack[TEST_STACK_SIZE];
static uint32_t stack1[TEST_STACK_SIZE];
static uint32_t stack2[TEST_STACK_SIZE];
static uint32_t stack3[TEST_STACK_SIZE];

static uint64_t queueBuffer[3];

static void DummyTask(void) {
    for (;;) {}
}

static void init_queue_test(void) {
    OS_Init();

    OS_Thread_Create(&producer, DummyTask, 1, producerStack, sizeof(producerStack));
    OS_Thread_Create(&consumer, DummyTask, 1, consumerStack, sizeof(consumerStack));
    OS_Thread_Create(&thread1, DummyTask, 1, stack1, sizeof(stack1));
    OS_Thread_Create(&thread2, DummyTask, 2, stack2, sizeof(stack2));
    OS_Thread_Create(&thread3, DummyTask, 3, stack3, sizeof(stack3));

    OS_Queue_Init(&queue, queueBuffer, 3, sizeof(uint64_t));
}

static void block_thread_on_list(OSThread *thread, OS_List *waitList) {
    OS_Scheduler_RemoveThreadFromReadyList(thread);
    OS_List_InsertByPriority(waitList, &thread->stateNode);
    thread->state = OS_THREAD_BLOCKED;
}

void test_queue_should_preserve_fifo_order_after_buffer_wraparound(void) {
    init_queue_test();

    uint64_t item1 = 11;
    uint64_t item2 = 22;
    uint64_t item3 = 33;
    uint64_t item4 = 44;
    uint64_t item5 = 55;
    uint64_t received = 0;

    OS_Current = &producer;

    OS_Queue_PutItem(&queue, &item1);
    OS_Queue_PutItem(&queue, &item2);
    OS_Queue_PutItem(&queue, &item3);

    OS_Queue_GetItem(&queue, &received);
    TEST_ASSERT_EQUAL_UINT64(item1, received);

    OS_Queue_GetItem(&queue, &received);
    TEST_ASSERT_EQUAL_UINT64(item2, received);

    OS_Queue_PutItem(&queue, &item4);
    OS_Queue_PutItem(&queue, &item5);

    OS_Queue_GetItem(&queue, &received);
    TEST_ASSERT_EQUAL_UINT64(item3, received);

    OS_Queue_GetItem(&queue, &received);
    TEST_ASSERT_EQUAL_UINT64(item4, received);

    OS_Queue_GetItem(&queue, &received);
    TEST_ASSERT_EQUAL_UINT64(item5, received);

    TEST_ASSERT_EQUAL_UINT16(0, queue.numberOfItems);
    TEST_ASSERT_EQUAL_UINT16(queue.head, queue.tail);
}

void test_queue_put_should_wake_only_highest_priority_reader(void) {
    init_queue_test();

    block_thread_on_list(&thread1, &queue.readWaitList);
    block_thread_on_list(&thread3, &queue.readWaitList);
    block_thread_on_list(&thread2, &queue.readWaitList);

    uint64_t item = 123;

    OS_Current = &producer;
    OS_Queue_PutItem(&queue, &item);

    TEST_ASSERT_EQUAL_UINT16(1, queue.numberOfItems);
    TEST_ASSERT_EQUAL_UINT32(2, queue.readWaitList.numberOfItems);

    TEST_ASSERT_EQUAL(OS_THREAD_READY, thread3.state);
    TEST_ASSERT_EQUAL(OS_THREAD_BLOCKED, thread2.state);
    TEST_ASSERT_EQUAL(OS_THREAD_BLOCKED, thread1.state);

    TEST_ASSERT_EQUAL_PTR(&thread2, queue.readWaitList.endNode.next->owner);
}

void test_queue_get_should_wake_only_highest_priority_writer(void) {
    init_queue_test();

    uint64_t item = 123;
    uint64_t received = 0;

    OS_Current = &producer;
    OS_Queue_PutItem(&queue, &item);

    block_thread_on_list(&thread1, &queue.writeWaitList);
    block_thread_on_list(&thread3, &queue.writeWaitList);
    block_thread_on_list(&thread2, &queue.writeWaitList);

    OS_Current = &consumer;
    OS_Queue_GetItem(&queue, &received);

    TEST_ASSERT_EQUAL_UINT64(item, received);
    TEST_ASSERT_EQUAL_UINT16(0, queue.numberOfItems);
    TEST_ASSERT_EQUAL_UINT32(2, queue.writeWaitList.numberOfItems);

    TEST_ASSERT_EQUAL(OS_THREAD_READY, thread3.state);
    TEST_ASSERT_EQUAL(OS_THREAD_BLOCKED, thread2.state);
    TEST_ASSERT_EQUAL(OS_THREAD_BLOCKED, thread1.state);

    TEST_ASSERT_EQUAL_PTR(&thread2, queue.writeWaitList.endNode.next->owner);
}