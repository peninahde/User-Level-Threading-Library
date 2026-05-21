#include "uthreads.h"

/**
* @brief Scheduler: Selects the next uthread to run.
*
* This function examines the READY queue and selects the next uthread for execution.
* It handles state transitions and triggers a context switch.
*/
void schedule_next(void);

/**
* @brief Context switch helper.
*
* Uses sigsetjmp and siglongjmp to save the current uthread's context and restore the
context of the next uthread.
*
* @param current Pointer to the current uthread's TCB.
* @param next Pointer to the next uthread's TCB.
*/
void context_switch(thread_t *current, thread_t *next);

/**
* @brief Timer signal handler.
*
* Registered as the handler for timer signals, this function updates global quantum
counters
* and initiates a scheduling decision when a quantum expires.
*
* @param signum The signal number, e.g., SIGVTALRM.
*/
void timer_handler(int signum);

/**
* @brief Initializes a uthread's jump buffer.
*
* Sets up the uthread's jump buffer for context switching by manually assigning the stack
pointer
* and program counter using sigsetjmp/siglongjmp techniques. You may need to perform
architecture-specific
* address translation. Use the provided jump.h / jump.c helper code for this assignment.
*
* @param tid Uthread ID.
* @param stack Pointer to the uthread's allocated stack, a char array.
* @param entry_point Pointer to the uthread's entry function.
*/
void setup_thread(int tid, char *stack, thread_entry_point entry_point);