// *********************************************************************
// Stress test verifying overall OS stability, race conditions, stack
// integrity, FPU context switching, message queues, counting semaphores,
// and mutex priority inheritance under concurrent load
// 
// Debugger watch variables:
//   stressTestResult       - TEST_RUNNING, TEST_PASS, TEST_FAIL
//   stressErrors           - total error count (must stay 0)
//   taskIterations         - execution counter per task (tasks 0..15)
//   queueDuplicates        - duplicate messages detected (must stay 0)
//   queueLostMessages      - missing messages detected (must stay 0)
//   semaphoreMaxInside     - peak tasks inside semaphore (must reach 2)
//   piInheritanceObserved  - priority inheritance boost count
//   piRestoreObserved      - priority restoration count
// *********************************************************************

#include "scheduler.h"
#include "task.h"
#include "port.h"
#include "queue.h"
#include "semaphore.h"
#include "mutex.h"
#include <stdint.h>

#define TEST_STACK_SIZE            192
#define TASK_COUNT                 16

#define TEST_DURATION_TICKS        300000 // 1 tick = 1 ms
#define MONITOR_INTERVAL_TICKS     1000
#define MAX_STAGNATION_WINDOWS     3

#define QUEUE_SIZE                 2
#define QUEUE_PRODUCERS            2
#define QUEUE_TRACK_WINDOW         2048U
#define QUEUE_TRACK_MASK           (QUEUE_TRACK_WINDOW - 1U)
#define QUEUE_LOST_GRACE           64U

#define SEMAPHORE_LIMIT            2

typedef enum {
    TEST_RUNNING = 0,
    TEST_PASS,
    TEST_FAIL

} TestResult;

typedef struct {
    uint32_t producer; // producer id
    uint32_t sequence; // producer packet counter (starts at 1)
    uint32_t check; // integrity checksum -> producer ^ sequence ^ 0xA5A5A5A5

} QueueMessage;

static OSThread tasks[TASK_COUNT];
_Alignas(8) static uint32_t stacks[TASK_COUNT][TEST_STACK_SIZE];

static OS_Queue_t queue;
static QueueMessage queueBuffer[QUEUE_SIZE];

static OS_Semaphore_t semaphore;
static OS_Mutex_t mutex;

// *************** TEST COUNTERS ***************
// test state

volatile TestResult stressTestResult = TEST_RUNNING;
volatile uint32_t stressErrors = 0;

volatile uint32_t taskIterations[TASK_COUNT] = {0};

// queue

volatile uint32_t producerSequence[QUEUE_PRODUCERS] = {0};
volatile uint32_t producerMessages[QUEUE_PRODUCERS] = {0};

volatile uint32_t consumer1Messages = 0;
volatile uint32_t consumer2Messages = 0;

static uint32_t receivedSequence[QUEUE_PRODUCERS][QUEUE_TRACK_WINDOW];

volatile uint32_t validatedQueueSequence[QUEUE_PRODUCERS] = {0};

volatile uint32_t queueDuplicates = 0;
volatile uint32_t queueLostMessages = 0;

// semaphore

volatile uint32_t semaphoreInside = 0;
volatile uint32_t semaphoreMaxInside = 0;

volatile uint32_t semaphoreEntries[3] = {0};

// mutex
volatile uint32_t mutexInside = 0;

volatile uint32_t sharedValue = 0;
volatile uint32_t sharedCheck = 0;

volatile uint32_t piInheritanceObserved = 0;
volatile uint32_t piRestoreObserved = 0;

// FPU

volatile uint32_t fpuTask1S16 = 0;
volatile uint32_t fpuTask1S31 = 0;

volatile uint32_t fpuTask2S16 = 0;
volatile uint32_t fpuTask2S31 = 0;

static void StressFail(void) {
    stressErrors++;
    stressTestResult = TEST_FAIL;

    OS_Port_Breakpoint();

    for (;;) {

    }
}

// pseudo random number generator
static inline uint16_t NextRand(uint16_t *state) {
    uint16_t lsb = *state & 1U;
    *state >>= 1U;

    if (lsb != 0U) {
        *state ^= 0xB400U;
    }

    return *state;
}

static void BusyWork(uint32_t iterations) {
    for (volatile uint32_t i = 0; i < iterations; i++) {
        __asm volatile ("nop");
    }
}

static uint32_t QueueMessageCheck(uint32_t producer, uint32_t sequence) {
    return producer ^ sequence ^ 0xA5A5A5A5U;
}

static inline __attribute__((always_inline)) void WriteFPU(uint32_t s16Value, uint32_t s31Value) {
    __asm volatile (
        "vmov s16, %0 \n\t"
        "vmov s31, %1"
        :: "r"(s16Value), "r"(s31Value)
    );
}

static inline __attribute__((always_inline)) void ReadFPU(uint32_t *s16Value, uint32_t *s31Value) {
    uint32_t r16;
    uint32_t r31;

    __asm volatile (
        "vmov %0, s16 \n\t"
        "vmov %1, s31"
        : "=r"(r16), "=r"(r31)
    );

    *s16Value = r16;
    *s31Value = r31;
}

// *********** QUEUE TRACKING ***********

// records received sequence and detects duplicates or unvalidated ring overwrites
static void QueueMarkReceived(const QueueMessage *message) {
    uint32_t producerIndex;
    uint32_t slotIndex;
    uint32_t criticalStatus;

    if (message->producer < 1U || message->producer > QUEUE_PRODUCERS) {
        StressFail();
    }

    if (message->sequence == 0U) {
        StressFail();
    }

    producerIndex = message->producer - 1U;
    slotIndex = (message->sequence - 1U) & QUEUE_TRACK_MASK;

    criticalStatus = OS_Port_EnterCritical();

    // sequence validated by the monitor must never appear again
    if (message->sequence <= validatedQueueSequence[producerIndex]) {
        queueDuplicates++;

        OS_Port_ExitCritical(criticalStatus);

        StressFail();
    }

    // sequence duplicate detection
    if (receivedSequence[producerIndex][slotIndex] == message->sequence) {
        queueDuplicates++;

        OS_Port_ExitCritical(criticalStatus);

        StressFail();
    }

    // unvalidated sequence overwrite detection
    if (receivedSequence[producerIndex][slotIndex] != 0U &&
        receivedSequence[producerIndex][slotIndex] > validatedQueueSequence[producerIndex]) {

        OS_Port_ExitCritical(criticalStatus);

        StressFail();
    }

    receivedSequence[producerIndex][slotIndex] = message->sequence;

    OS_Port_ExitCritical(criticalStatus);
}

// verifies all packets older than the newest QUEUE_LOST_GRACE were received
// clears their tracking slots for reuse, and fails if any packet was lost
static void QueueValidateOldMessages(uint32_t producerIndex) {
    uint32_t currentSequence = producerSequence[producerIndex];

    if (currentSequence <= QUEUE_LOST_GRACE) {
        return;
    }

    uint32_t verifyUpTo = currentSequence - QUEUE_LOST_GRACE;

    while (validatedQueueSequence[producerIndex] < verifyUpTo) {
        uint32_t sequence = validatedQueueSequence[producerIndex] + 1U;
        uint32_t slotIndex = (sequence - 1U) & QUEUE_TRACK_MASK;
        uint32_t criticalStatus = OS_Port_EnterCritical();

        if (receivedSequence[producerIndex][slotIndex] != sequence) {
            queueLostMessages++;

            OS_Port_ExitCritical(criticalStatus);

            StressFail();
        }

        receivedSequence[producerIndex][slotIndex] = 0U;
        validatedQueueSequence[producerIndex] = sequence;

        OS_Port_ExitCritical(criticalStatus);
    }
}

// *********** SCHEDULER ***********

static void SchedulerTask1(void) {
    uint16_t rng = 0x1ACEU;

    for (;;) {
        BusyWork(100U + (NextRand(&rng) & 0x3FFU));
        taskIterations[0]++;

        OS_Delay(1U + (NextRand(&rng) & 0x03U));
    }
}

static void SchedulerTask2(void) {
    uint16_t rng = 0x2B41U;

    for (;;) {
        BusyWork(100U + (NextRand(&rng) & 0x3FFU));
        taskIterations[1]++;

        OS_Delay(1U + (NextRand(&rng) & 0x03U));
    }
}

static void SchedulerTask3(void) {
    uint16_t rng = 0x3C92U;

    for (;;) {
        BusyWork(100U + (NextRand(&rng) & 0x3FFU));
        taskIterations[2]++;

        OS_Delay(1U + (NextRand(&rng) & 0x03U));
    }
}

// *********** QUEUE PRODUCERS ***********

static void QueueProducer1(void) {
    QueueMessage message;
    uint16_t rng = 0x4D13U;

    for (;;) {
        uint32_t burst = 1U + (NextRand(&rng) & 0x03U);

        for (uint32_t i = 0; i < burst; i++) {
            producerSequence[0]++;
            message.producer = 1U;
            message.sequence = producerSequence[0];
            message.check = QueueMessageCheck(message.producer, message.sequence);

            OS_Queue_PutItem(&queue, &message);

            producerMessages[0]++;
            taskIterations[3]++;

            BusyWork(NextRand(&rng) & 0xFFU);
        }

        OS_Delay(1U + (NextRand(&rng) & 0x07U));
    }
}

static void QueueProducer2(void) {
    QueueMessage message;
    uint16_t rng = 0x5E77U;

    for (;;) {
        uint32_t burst = 1U + (NextRand(&rng) & 0x03U);

        for (uint32_t i = 0; i < burst; i++) {
            producerSequence[1]++;
            message.producer = 2U;
            message.sequence = producerSequence[1];
            message.check = QueueMessageCheck(message.producer, message.sequence);

            OS_Queue_PutItem(&queue, &message);

            producerMessages[1]++;
            taskIterations[4]++;

            BusyWork(NextRand(&rng) & 0xFFU);
        }

        OS_Delay(1U + (NextRand(&rng) & 0x07U));
    }
}

// *********** QUEUE CONSUMERS ***********

static void QueueConsumer1(void) {
    QueueMessage message;
    uint16_t rng = 0x6F09U;

    for (;;) {
        OS_Queue_GetItem(&queue, &message);

        if (message.check != QueueMessageCheck(message.producer, message.sequence)) {
            StressFail();
        }

        QueueMarkReceived(&message);
        consumer1Messages++;
        taskIterations[5]++;

        BusyWork(NextRand(&rng) & 0x1FFU);

        OS_Delay(1U + (NextRand(&rng) & 0x03U));
    }
}

static void QueueConsumer2(void) {
    QueueMessage message;
    uint16_t rng = 0x7A21U;

    for (;;) {
        OS_Queue_GetItem(&queue, &message);

        if (message.check != QueueMessageCheck(message.producer, message.sequence)) {
            StressFail();
        }

        QueueMarkReceived(&message);
        consumer2Messages++;
        taskIterations[6]++;

        BusyWork(NextRand(&rng) & 0x1FFU);

        OS_Delay(1U + (NextRand(&rng) & 0x03U));
    }
}

// *********** SEMAPHORE ***********

// check that no more than SEMAPHORE_LIMIT tasks use the semaphore at the same time
static void SemaphoreWorker(uint32_t taskIndex, uint32_t workerIndex, uint16_t *rng) {
    uint32_t criticalStatus;

    for (;;) {
        OS_Semaphore_Take(&semaphore);

        criticalStatus = OS_Port_EnterCritical();

        semaphoreInside++;

        if (semaphoreInside > semaphoreMaxInside) {
            semaphoreMaxInside = semaphoreInside;
        }

        if (semaphoreInside > SEMAPHORE_LIMIT) {
            OS_Port_ExitCritical(criticalStatus);

            StressFail();
        }

        semaphoreEntries[workerIndex]++;

        OS_Port_ExitCritical(criticalStatus);

        BusyWork(200U + (NextRand(rng) & 0x7FFU));

        criticalStatus = OS_Port_EnterCritical();

        if (semaphoreInside == 0U) {
            OS_Port_ExitCritical(criticalStatus);

            StressFail();
        }

        semaphoreInside--;

        OS_Port_ExitCritical(criticalStatus);

        OS_Semaphore_Give(&semaphore);

        taskIterations[taskIndex]++;

        OS_Delay(1U + (NextRand(rng) & 0x03U));
    }
}

static void SemaphoreTask1(void) {
    uint16_t rng = 0x8123U;

    SemaphoreWorker(7, 0, &rng);
}

static void SemaphoreTask2(void) {
    uint16_t rng = 0x9234U;

    SemaphoreWorker(8, 1, &rng);
}

static void SemaphoreTask3(void) {
    uint16_t rng = 0xA345U;

    SemaphoreWorker(9, 2, &rng);
}

// *********** MUTEX AND PRIORITY INHERITANCE ***********

static void MutexEnterCheck(void) {
    uint32_t criticalStatus = OS_Port_EnterCritical();

    mutexInside++;

    if (mutexInside != 1U) {
        OS_Port_ExitCritical(criticalStatus);

        StressFail();
    }

    OS_Port_ExitCritical(criticalStatus);
}

static void MutexExitCheck(void) {
    uint32_t criticalStatus = OS_Port_EnterCritical();

    if (mutexInside != 1U) {
        OS_Port_ExitCritical(criticalStatus);

        StressFail();
    }

    mutexInside--;

    OS_Port_ExitCritical(criticalStatus);
}

static void MutexLowTask(void) {
    uint16_t rng = 0xB456U;

    for (;;) {
        uint32_t inheritanceObservedThisLock = 0U;

        OS_Mutex_Take(&mutex);

        MutexEnterCheck();

        sharedValue++;

        // hold the mutex so the high priority task can try to take it
        for (uint32_t i = 0; i < 4U; i++) {
            BusyWork(500U + (NextRand(&rng) & 0x07FFU));

            // if priority was raised it must match the high priority waiter
            if (tasks[10].priority != tasks[10].basePriority) {
                if (tasks[10].priority != tasks[12].priority) {
                    StressFail();
                }

                inheritanceObservedThisLock = 1U;
            }
        }

        sharedCheck = sharedValue * 2U;

        MutexExitCheck();

        OS_Mutex_Give(&mutex);

        // verify base priority is restored after releasing the mutex
        if (inheritanceObservedThisLock != 0U) {
            piInheritanceObserved++;

            if (tasks[10].priority != tasks[10].basePriority) {
                StressFail();
            }

            piRestoreObserved++;
        }

        taskIterations[10]++;

        OS_Delay(2U + (NextRand(&rng) & 0x07U));
    }
}

static void MutexMediumTask(void) {
    uint16_t rng = 0xC567U;

    for (;;) {
        BusyWork(500U + (NextRand(&rng) & 0x0FFFU));
        taskIterations[11]++;

        OS_Delay(1U + (NextRand(&rng) & 0x03U));
    }
}

static void MutexHighTask(void) {
    uint16_t rng = 0xD678U;

    for (;;) {
        OS_Delay(1U + (NextRand(&rng) & 0x03U));

        OS_Mutex_Take(&mutex);

        MutexEnterCheck();

        if (sharedCheck != sharedValue * 2U) {
            StressFail();
        }

        BusyWork(100U + (NextRand(&rng) & 0x1FFU));

        MutexExitCheck();

        OS_Mutex_Give(&mutex);

        taskIterations[12]++;

        OS_Delay(2U + (NextRand(&rng) & 0x07U));
    }
}

// *********** FPU ***********

static void FPUTask1(void) {
    uint16_t rng = 0xE789U;

    for (;;) {
        uint32_t expectedS16 = 0x3F000000U ^ ((uint32_t)NextRand(&rng) << 4U);
        uint32_t expectedS31 = 0x40400000U ^ ((uint32_t)NextRand(&rng) << 3U);

        WriteFPU(expectedS16, expectedS31);

        BusyWork(300U + (NextRand(&rng) & 0x3FFU));

        OS_Delay(2U + (NextRand(&rng) & 0x03U));

        BusyWork(200U + (NextRand(&rng) & 0x3FFU));

        uint32_t s16Value;
        uint32_t s31Value;

        ReadFPU(&s16Value, &s31Value);

        fpuTask1S16 = s16Value;
        fpuTask1S31 = s31Value;

        if (s16Value != expectedS16 || s31Value != expectedS31) {
            StressFail();
        }

        taskIterations[13]++;
    }
}

static void FPUTask2(void) {
    uint16_t rng = 0xF89AU;

    for (;;) {
        uint32_t expectedS16 = 0x40000000U ^ ((uint32_t)NextRand(&rng) << 5U);
        uint32_t expectedS31 = 0x40800000U ^ ((uint32_t)NextRand(&rng) << 2U);

        WriteFPU(expectedS16, expectedS31);

        BusyWork(300U + (NextRand(&rng) & 0x3FFU));

        OS_Delay(2U + (NextRand(&rng) & 0x07U));

        BusyWork(200U + (NextRand(&rng) & 0x3FFU));

        uint32_t s16Value;
        uint32_t s31Value;

        ReadFPU(&s16Value, &s31Value);

        fpuTask2S16 = s16Value;
        fpuTask2S31 = s31Value;

        if (s16Value != expectedS16 || s31Value != expectedS31) {
            StressFail();
        }

        taskIterations[14]++;
    }
}

// *********** MONITOR ***********

// monitors task progress and system health and validates final results
static void MonitorTask(void) {
    uint32_t startTick = OS_GetTickCount();

    uint32_t previousIterations[TASK_COUNT - 1] = {0};
    uint8_t stagnationCtr[TASK_COUNT - 1] = {0};

    OS_Delay(MONITOR_INTERVAL_TICKS);

    for (uint32_t i = 0; i < TASK_COUNT - 1; i++) {
        previousIterations[i] = taskIterations[i];
    }

    while ((OS_GetTickCount() - startTick) < TEST_DURATION_TICKS) {
        OS_Delay(MONITOR_INTERVAL_TICKS);

        // detect if some task makes no progress for MAX_STAGNATION_WINDOWS consecutive windows
        for (uint32_t i = 0; i < TASK_COUNT - 1; i++) {
            if (taskIterations[i] == previousIterations[i]) {
                stagnationCtr[i]++;
            } else {
                stagnationCtr[i] = 0U;
            }

            if (stagnationCtr[i] >= MAX_STAGNATION_WINDOWS) {
                StressFail();
            }

            previousIterations[i] = taskIterations[i];
        }

        for (uint32_t producer = 0; producer < QUEUE_PRODUCERS; producer++) {
            QueueValidateOldMessages(producer);
        }

        // check if stack corruption occurred
        for (uint32_t i = 0; i < TASK_COUNT; i++) {
            OS_Task_CheckStackPattern(&tasks[i]);
        }

        if (semaphoreInside > SEMAPHORE_LIMIT) {
            StressFail();
        }

        if (mutexInside > 1U) {
            StressFail();
        }

        if (queueDuplicates != 0U || queueLostMessages != 0U || stressErrors != 0U) {
            StressFail();
        }
    }

    // final post test validation: stack integrity, zero errors and full test coverage
    for (uint32_t i = 0; i < TASK_COUNT; i++) {
        OS_Task_CheckStackPattern(&tasks[i]);
    }

    if (queueDuplicates != 0U || queueLostMessages != 0U) {
        StressFail();
    }

    if (semaphoreMaxInside != SEMAPHORE_LIMIT) {
        StressFail();
    }

    if (semaphoreEntries[0] == 0U || semaphoreEntries[1] == 0U || semaphoreEntries[2] == 0U) {
        StressFail();
    }

    if (mutexInside > 1U) {
        StressFail();
    }

    if (piInheritanceObserved == 0U || piRestoreObserved == 0U) {
        StressFail();
    }

    if (sharedValue == 0U) {
        StressFail();
    }

    if (producerMessages[0] == 0U || producerMessages[1] == 0U || consumer1Messages == 0U || consumer2Messages == 0U) {
        StressFail();
    }

    if (stressErrors != 0U) {
        StressFail();
    }

    taskIterations[15]++;
    stressTestResult = TEST_PASS;

    OS_Port_Breakpoint();

    for (;;) {

    }
}

void OS_Test_Stress_Run(void) {
    OS_Init();

    OS_Queue_Init(&queue, queueBuffer, QUEUE_SIZE, sizeof(QueueMessage));
    OS_SemaphoreCount_Init(&semaphore, SEMAPHORE_LIMIT);
    OS_Mutex_Init(&mutex);

    OS_Thread_Create(&tasks[0], SchedulerTask1, 3, stacks[0], sizeof(stacks[0]));
    OS_Thread_Create(&tasks[1], SchedulerTask2, 3, stacks[1], sizeof(stacks[1]));
    OS_Thread_Create(&tasks[2], SchedulerTask3, 3, stacks[2], sizeof(stacks[2]));

    OS_Thread_Create(&tasks[3], QueueProducer1, 7, stacks[3], sizeof(stacks[3]));
    OS_Thread_Create(&tasks[4], QueueProducer2, 7, stacks[4], sizeof(stacks[4]));
    OS_Thread_Create(&tasks[5], QueueConsumer1, 7, stacks[5], sizeof(stacks[5]));
    OS_Thread_Create(&tasks[6], QueueConsumer2, 7, stacks[6], sizeof(stacks[6]));

    OS_Thread_Create(&tasks[7], SemaphoreTask1, 6, stacks[7], sizeof(stacks[7]));
    OS_Thread_Create(&tasks[8], SemaphoreTask2, 6, stacks[8], sizeof(stacks[8]));
    OS_Thread_Create(&tasks[9], SemaphoreTask3, 6, stacks[9], sizeof(stacks[9]));

    OS_Thread_Create(&tasks[10], MutexLowTask, 2, stacks[10], sizeof(stacks[10]));
    OS_Thread_Create(&tasks[11], MutexMediumTask, 8, stacks[11], sizeof(stacks[11]));
    OS_Thread_Create(&tasks[12], MutexHighTask, 12, stacks[12], sizeof(stacks[12]));

    OS_Thread_Create(&tasks[13], FPUTask1, 10, stacks[13], sizeof(stacks[13]));
    OS_Thread_Create(&tasks[14], FPUTask2, 11, stacks[14], sizeof(stacks[14]));

    OS_Thread_Create(&tasks[15], MonitorTask, 15, stacks[15], sizeof(stacks[15]));

    OS_Start();

    for (;;) {

    }
}