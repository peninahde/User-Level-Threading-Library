#include "uthreads.h"
#include "queue.h"

static thread_t thread_pool[MAX_THREAD_NUM];
static char thread_stack[MAX_THREAD_NUM][STACK_SIZE];
queue ready_queue;
int current_tid;
static int global_quantum_usecs;
static int total_quantum_count;
void schedule_next(void);
void context_switch(thread_t *current, thread_t *next);
void timer_handler(int signum);
void setup_thread(int tid, char *stack, thread_entry_point entry_point);
void mask(sigset_t *old_mask); 
void unmask(sigset_t *old_mask);



int uthread_init(int quantum_usecs){
    if (quantum_usecs <= 0) {
        fprintf(stderr, "thread library error: quantum_usecs must be positive\n");
        return -1;
    }
    global_quantum_usecs = quantum_usecs;
    total_quantum_count = 1;
    thread_pool[0].quantums = 1;
    thread_pool[0].entry = NULL;
    thread_pool[0].sleep_until = 0;
    thread_pool[0].state = THREAD_RUNNING;
    thread_pool[0].tid = 0;
    current_tid = 0;
    init_queue(&ready_queue);

    //signal handler
    struct sigaction sa;
    struct itimerval timer;
    sa.sa_handler = timer_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    if (sigaction(SIGVTALRM, &sa, NULL) == -1) {
        fprintf(stderr, "system error: sigaction failed\n");
        exit(1);
    }
    // Configure the virtual timer.
    timer.it_value.tv_sec = quantum_usecs / 1000000; //need to make sure it is legal in whole seconds
    timer.it_value.tv_usec = quantum_usecs % 1000000; //remainder will be the microseconds
    timer.it_interval.tv_sec = timer.it_value.tv_sec; //intervals must match the initial values
    timer.it_interval.tv_usec = timer.it_value.tv_usec; 
    
    if (setitimer(ITIMER_VIRTUAL, &timer, NULL) == -1) {
        perror("setitimer");
        return 1;
    }
    
    return 0;
}

int uthread_spawn(thread_entry_point entry_point){
    if (entry_point == NULL) {
        fprintf(stderr, "thread library error: entry_point must be non-null\n");
        return -1;
    }
    sigset_t old_mask;
    mask(&old_mask);

    int new_id = -1;
    for (int i = 0; i < MAX_THREAD_NUM; i++) {
        if (thread_pool[i].state == THREAD_UNUSED || thread_pool[i].state == THREAD_TERMINATED) {
            new_id = i;
            break;
        }
    }
    if(new_id == -1) {
        fprintf(stderr, "thread library error: max-threads reached\n");
        unmask(&old_mask); //Remove mask if we can't add a thread
        return -1;
    }
    setup_thread(new_id, thread_stack[new_id], entry_point);
    unmask(&old_mask);
    return new_id;
}

int uthread_terminate(int tid){
    if (tid < 0 || tid >= MAX_THREAD_NUM) { //Invalid tid
        fprintf(stderr, "thread library error: thread id %d is out of bounds\n", tid);
        return -1;
    }
    sigset_t old_mask;
    mask(&old_mask);
    if(tid == 0) {
        struct itimerval stop_timer = {0};
        if (setitimer(ITIMER_VIRTUAL, &stop_timer, NULL) == -1) {
            fprintf(stderr, "system error: failed to stop timer\n");
            exit(1);
        }
        exit(0);
    }
    if (thread_pool[tid].state == THREAD_UNUSED || thread_pool[tid].state == THREAD_TERMINATED) { //Invalid thread
        fprintf(stderr, "thread library error: thread id %d does not exist\n", tid);
        unmask(&old_mask);
        return -1;
    }
    remove_from_queue_by_id(&ready_queue, tid); //If not in ready does nothing
    thread_pool[tid].state = THREAD_TERMINATED;
    if(tid ==  current_tid) { //If self schedules the next thread
        schedule_next();
        while(1); //For compiler optimizations
    }
    unmask(&old_mask);
    return 0;
}

int uthread_block(int tid){
    if (tid < 0 || tid >= MAX_THREAD_NUM) {
        fprintf(stderr, "thread library error: thread id %d is out of bounds\n", tid);
        return -1;
    }
    if (tid == 0) {
        fprintf(stderr, "thread library error: cannot block main thread");
        return -1;
    }
    sigset_t old_mask;
    mask(&old_mask);
    if (thread_pool[tid].state == THREAD_UNUSED || thread_pool[tid].state == THREAD_TERMINATED) { //Invalid thread
        fprintf(stderr, "thread library error: thread id %d does not exist\n", tid);
        unmask(&old_mask);
        return -1;
    }
    remove_from_queue_by_id(&ready_queue, tid);
    thread_pool[tid].state = THREAD_BLOCKED;

    //check if the thread is already sleeping, if so we flag it to show it is also blocked
    if (thread_pool[tid].sleep_until > 0) {
        thread_pool[tid].sleep_until = -thread_pool[tid].sleep_until;
    }

    if (tid == current_tid) {
        schedule_next();
    }
    unmask(&old_mask);
    return 0;
}

int uthread_resume(int tid){
    if (tid < 0 || tid >= MAX_THREAD_NUM) {
        fprintf(stderr, "thread library error: thread id %d is out of bounds\n", tid);
        return -1;
    }
    sigset_t old_mask;
    mask(&old_mask);
    if (thread_pool[tid].state == THREAD_UNUSED || thread_pool[tid].state == THREAD_TERMINATED) { //Invalid thread
        fprintf(stderr, "thread library error: thread id %d does not exist\n", tid);
        unmask(&old_mask);
        return -1;
    }
    //if the thread was sleeping and was also explicitly blocked- just unblock 
    if (thread_pool[tid].state == THREAD_BLOCKED) {
        if (thread_pool[tid].sleep_until < 0) { 
            thread_pool[tid].sleep_until = -thread_pool[tid].sleep_until; //turn it back to positive so it's just sleeping and not blocked
            unmask(&old_mask);
            return 0;
        }
        //if it was just blocked and wasn't sleeping, unblock it
        if (thread_pool[tid].sleep_until == 0){
            enqueue(&ready_queue, tid);
            thread_pool[tid].state = THREAD_READY;
        }
    }
    unmask(&old_mask);
    return 0;
}

int uthread_sleep(int num_quantums){
    if (current_tid == 0) {
        fprintf(stderr, "thread library error: main thread cannot sleep\n");
        return -1;
    }
    if (num_quantums <= 0) {
        fprintf(stderr, "thread library error: sleep duration must be positive\n");
        return -1;
    }

    sigset_t old_mask;
    mask(&old_mask);

    thread_pool[current_tid].sleep_until = total_quantum_count + num_quantums + 1;
    thread_pool[current_tid].state = THREAD_BLOCKED;
    schedule_next();
    unmask(&old_mask);
    return 0;
}

int uthread_get_tid(){
    return current_tid;
}

int uthread_get_total_quantums(){
    return total_quantum_count;
}

int uthread_get_quantums(int tid){
    if (tid < 0 || tid >= MAX_THREAD_NUM){
        fprintf(stderr, "thread library error: thread id %d is out of bounds\n", tid);
        return -1;
    }
    if (thread_pool[tid].state == THREAD_UNUSED) {
        fprintf(stderr, "thread library error: thread id %d does not exist\n", tid);
        return -1; 
    }
    return thread_pool[tid].quantums;
}

/**
* @brief Scheduler: Selects the next uthread to run.
*
* This function examines the READY queue and selects the next uthread for execution.
* It handles state transitions and triggers a context switch.
*/
void schedule_next(void){ 
    total_quantum_count++;

    //check if any threads have woken up 
    for (int i = 0; i < MAX_THREAD_NUM; i++){
        int original_timer = thread_pool[i].sleep_until;
        int target_quantum = abs(original_timer);
        //check if it is sleeping and needs to be woken up
        if (target_quantum > 0 && total_quantum_count >= target_quantum) {
            thread_pool[i].sleep_until = 0; //clear the timer if it's up
            //check if it's still blocked though by seeing if the timer was negative
            if(original_timer < 0){
                continue; //keep it blocked
            }
            thread_pool[i].state = THREAD_READY;
            enqueue(&ready_queue, i);
        }
    }

    int old_tid = current_tid;

    if (thread_pool[old_tid].state == THREAD_RUNNING) {
        thread_pool[old_tid].state = THREAD_READY;
        enqueue(&ready_queue, old_tid);
    }

    int new_tid = dequeue(&ready_queue); 
    if (new_tid == -1) {
        fprintf(stderr, "thread library error: deadlock detected - no threads ready to run\n");
        exit(1);
    }
    current_tid = new_tid;
    thread_pool[new_tid].quantums++;
    
    struct itimerval timer; // we need to make sure the timer resets manually for the new thread
    timer.it_value.tv_sec = global_quantum_usecs / 1000000;
    timer.it_value.tv_usec = global_quantum_usecs % 1000000;
    timer.it_interval.tv_sec = timer.it_value.tv_sec;
    timer.it_interval.tv_usec = timer.it_value.tv_usec;

    if (setitimer(ITIMER_VIRTUAL, &timer, NULL) == -1) {
        fprintf(stderr, "system error: setitimer failed\n");
        exit(1);
    }
    if (old_tid != new_tid) {
        context_switch(&thread_pool[old_tid], &thread_pool[new_tid]);
    } else {
        thread_pool[current_tid].state = THREAD_RUNNING;
    }
}


/**
* @brief Context switch helper.
*
* Uses sigsetjmp and siglongjmp to save the current uthread's context and restore the
context of the next uthread.
*
* @param current Pointer to the current uthread's TCB.
* @param next Pointer to the next uthread's TCB.
*/
void context_switch(thread_t *current, thread_t *next){
    if (sigsetjmp(current->env, 1) == 0) {
        current_tid = next->tid;
        next->state = THREAD_RUNNING;
        siglongjmp(next->env, 1);
    }
    thread_pool[current_tid].state = THREAD_RUNNING; //this is for the second call when we resume and skip the if statement bc its == 1.
}

/**
* @brief Timer signal handler.
*
* Registered as the handler for timer signals, this function updates global quantum
counters
* and initiates a scheduling decision when a quantum expires.
*
* @param signum The signal number, e.g., SIGVTALRM.
*/
void timer_handler(int signum){
    //block SIGVTALRM so another one doesn't interrupt this
    (void)signum; //Gets rid of warning 
    sigset_t old_mask;
    mask(&old_mask);

    //call the schedule_next()
    schedule_next();

    //unmask/block the SIGVTALRM 
    unmask(&old_mask);
}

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
void setup_thread(int tid, char *stack, thread_entry_point entry_point){
    thread_pool[tid].tid = tid;
    thread_pool[tid].entry = entry_point;
    if(thread_pool[tid].state != THREAD_TERMINATED){
        thread_pool[tid].quantums = 0;
    }
    thread_pool[tid].sleep_until = 0;
    thread_pool[tid].state = THREAD_READY;
    setup_jmpbuff(&thread_pool[tid].env, stack, STACK_SIZE, entry_point);
    enqueue(&ready_queue, tid);
}

/**
 * @brief Blocks SIGVTALRM and saves the previous signal mask.
 * @param old_mask Pointer to a sigset_t where the current mask will be saved.
 */
void mask(sigset_t *old_mask) {
    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGVTALRM);
    
    if (sigprocmask(SIG_BLOCK, &mask, old_mask) < 0) {
        fprintf(stderr, "system error: failed to block signals\n");
        exit(1);
    }
}

/**
 * @brief Restores the signal mask to a previously saved state.
 * @param old_mask Pointer to the sigset_t containing the mask to restore.
 */
void unmask(sigset_t *old_mask) {
    if (sigprocmask(SIG_SETMASK, old_mask, NULL) < 0) {
        fprintf(stderr, "system error: failed to restore signals\n");
        exit(1);
    }
}
