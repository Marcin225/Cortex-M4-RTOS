#include "port.h"
#include "cmsis_gcc.h"
#include "list.h"
#include "scheduler.h"
#include "rtos_assert.h"
#include "rtos_config.h"

#include "stm32l476xx.h"
#include "stm32l4xx_ll_cortex.h"
#include <stdint.h>
#include <sys/types.h>

// initializes the initial thread stack frame for the first context restore
uint32_t *OS_Port_InitStack(OSThreadHandler threadHandler, void *stkMem, size_t stkSize) {
    uint32_t *sp = (uint32_t *)(((uint32_t)stkMem + stkSize) & ~7U); // align stack pointer to the next lower 8-byte boundary

    // Cortex-M hardware automatically saves these registers on exception entry
    *(--sp) = 1U << 24; // PSR
    *(--sp) = (uint32_t)threadHandler; // PC
    *(--sp) = 0x13131313; // LR
    *(--sp) = 0x12121212; // R12
    *(--sp) = 0x03030303; // R3
    *(--sp) = 0x02020202; // R2
    *(--sp) = 0x01010101; // R1
    *(--sp) = 0x00000000; // R0

    // software-saved registers: manually push the remaining CPU context
    *(--sp) = 0xFFFFFFFD; // init EXC_RETURN: thread mode, PSP, basic frame
    *(--sp) = 0x11111111; // R11
    *(--sp) = 0x10101010; // R10
    *(--sp) = 0x09090909; // R9
    *(--sp) = 0x08080808; // R8
    *(--sp) = 0x07070707; // R7
    *(--sp) = 0x06060606; // R6
    *(--sp) = 0x05050505; // R5
    *(--sp) = 0x04040404; // R4

    return sp; 
}

// configures RTOS exception priorities
void OS_Port_Init(void) {
    // 0xE000ED20 -> System handler priority register 3 (SHPR3)
    *(volatile uint32_t *)0xE000ED20 &= ~((0xFFU << 24) | (0xFF << 16)); // clear priority bits

    // PendSV must have the lowest priority so context switching happens
    // only after higher-priority interrupts have completed
    *(volatile uint32_t *)0xE000ED20 |= (0xF0U << 16); // set PendSV priority = 15 (lowest)

    // SysTick runs slightly above PendSV so if both exceptions are pending at the same time,
    // tick processing runs first
    *(volatile uint32_t *)0xE000ED20 |= (0xE0U << 24); // set SysTick priority = 14
}

void OS_Port_RequestContextSwitch(void) {

    *(volatile uint32_t *)0xE000ED04 |= (1U << 28); // set PendSV interrupt status to pending
}

void OS_Port_EnableTick(void) {

    LL_SYSTICK_EnableIT(); // enable SysTick (after initializing all threads);
}

uint32_t OS_Port_EnterCritical(void) {
    uint32_t prev = __get_BASEPRI();
    __set_BASEPRI(OS_BASEPRI_MASK);
    __DSB(); // finish pending memory accesses
    __ISB(); // synchronize instruction execution

    return prev; // save previous BASEPRI
}

void OS_Port_ExitCritical(uint32_t prevBASEPRI) {
    __set_BASEPRI(prevBASEPRI);
}

// returns the index of the highest set priority bit
uint8_t OS_Port_CalculatePriorityIdx(uint32_t value) {
    return 31 - __CLZ(value);
}

void OS_Port_WaitForInterrupt(void) {
    __WFI();
}

void OS_Port_DisableInterrupts(void) {
    __disable_irq(); 
}

void OS_Port_Breakpoint(void) {
    __BKPT(0); // stop the debugger at this line
}

uint32_t OS_Port_InterruptProgramStatusRegister(void) {
    uint32_t value = __get_IPSR(); // non zero if executing inside an interrupt

    return value;
}