#include "uthreads.h"
#include "uthread_helper.h"

static thread_t thread_pool[MAX_THREAD_NUM];
static char thread_stack[MAX_THREAD_NUM][STACK_SIZE];
/*
External Interface
*/
int uthread_init(int quantum_usecs){
    //fill in 
    return 0;
}

int uthread_spawn(thread_entry_point entry_point){
    //fill in 
    return 0;
}

int uthread_terminate(int tid){
    //fill in 
    return 0;
}

int uthread_block(int tid){
    //fill in 
    return 0;
}

int uthread_resume(int tid){
    //fill in 
    return 0;
}

int uthread_sleep(int num_quantums){
    //fill in 
    return 0;
}

int uthread_get_tid(){
    //fill in 
    return 0;
}

int uthread_get_total_quantums(){
    //fill in 
    return 0;
}

int uthread_get_quantums(int tid){
    //fill in 
    return 0;
}

/*
Internal Helper functions and structures
*/
void schedule_next(void){
    //fill in 
}
void context_switch(thread_t *current, thread_t *next){
    //fill in 
}

void timer_handler(int signum){
    //fill in 
}

void setup_thread(int tid, char *stack, thread_entry_point entry_point){
    //fill in 
}
