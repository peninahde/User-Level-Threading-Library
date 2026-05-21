#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <unistd.h>    // Required for fork()
#include <sys/wait.h>  // Required for waitpid()
#include "../queue.h"

// Helper function: Runs a test function inside a child process 
// and asserts that the child process exited with status code 1.
void assert_program_exits(void (*test_func)()) {
    pid_t pid = fork();
    
    if (pid < 0) {
        perror("Fork failed");
        exit(1);
    }
    
    if (pid == 0) {
        // Inside the child process: run the code that triggers exit(1)
        test_func();
        
        // If the implementation failed to call exit(1), the child keeps running.
        // We force an exit(0) here to signal to the parent that it didn't crash.
        exit(0); 
    } else {
        // Inside the parent process: wait for the child to finish
        int status;
        waitpid(pid, &status, 0);
        
        // Verify that the child process actually exited due to an exit() call
        assert(WIFEXITED(status));
        
        // Verify that the exit status code is exactly 1
        assert(WEXITSTATUS(status) == 1);
    }
}

// Helper function to check if an ID exists anywhere in the queue's active range
int is_id_in_queue(queue* q, int target_id) {
    int current_size = q->size;
    int idx = q->front_idx;
    for (int i = 0; i < current_size; i++) {
        if (q->items[idx] == target_id) {
            return 1; // Found it
        }
        idx = (idx + 1) % MAX_THREAD_NUM;
    }
    return 0; // Not found
}

// --- The Core Tests ---



void test_remove_id_not_found() {
    printf("Running test_remove_id_not_found...\n");
    queue q;
    init_queue(&q);

    for (int i = 0; i < 90; i++) {
        enqueue(&q, i);
    }

    for (int i = 0; i < 50; i++) {
        dequeue(&q);
    }
    for (int i = 0; i < 20; i++) {
        enqueue(&q, i + 100);
    }
    int size = q.size;
    remove_from_queue_by_id(&q, 1000);
    assert(size == q.size);
    printf("-> Passed!\n\n");
}

void test_remove_front_less_than_rear() {
    printf("Running test_remove_front_less_than_rear...\n");
    queue q;
    init_queue(&q);

    for (int i = 0; i < 90; i++) {
        enqueue(&q, i);
    }
    remove_from_queue_by_id(&q, 50);
    int found = is_id_in_queue(&q, 50);
    assert(found == 0);
    printf("-> Passed!\n\n");
}

void test_remove_rear_less_than_front() {
    printf("Running test_remove_rear_less_than_front...\n");
    queue q;
    init_queue(&q);

    for (int i = 0; i < 90; i++) {
        enqueue(&q, i);
    }

    for (int i = 0; i < 20; i++) {
        dequeue(&q);
    }
    for (int i = 0; i < 20; i++) {
        enqueue(&q, i + 100);
    }

    remove_from_queue_by_id(&q, 110);
    int found = is_id_in_queue(&q, 110);
    assert(found == 0);
    printf("-> Passed!\n\n");
}

void test_remove_from_full_queue() {
    printf("Running test_remove_from_full_queue...\n");
    queue q;
    init_queue(&q);
    for (int i = 0; i < 100; i++) {
        enqueue(&q, i);
    }
    remove_from_queue_by_id(&q, 50);
    int found = is_id_in_queue(&q, 50);
    assert(found == 0);
    printf("-> Passed!\n\n");
}

void test_remove_from_front() {
    printf("Running test_remove_from_front...\n");
    queue q;
    init_queue(&q);
    for (int i = 0; i < 100; i++) {
        enqueue(&q, i);
    }
    remove_from_queue_by_id(&q, 0);
    int found = is_id_in_queue(&q, 0);
    assert(found == 0);
    printf("-> Passed!\n\n");
}

void test_remove_from_back() {
    printf("Running test_remove_from_back...\n");
    queue q;
    init_queue(&q);
    for (int i = 0; i < 100; i++) {
        enqueue(&q, i);
    }
    remove_from_queue_by_id(&q, 99);
    int found = is_id_in_queue(&q,99);
    assert(found == 0);
    printf("-> Passed!\n\n");
}

void test_initialization() {
    printf("Running test_initialization...\n");
    queue q;
    init_queue(&q);
    assert(q.size == 0);
    printf("-> Passed!\n\n");
}

// This function is MEANT to crash the process
void trigger_overflow() {
    queue q;
    init_queue(&q);
    for (int i = 0; i <= MAX_THREAD_NUM; i++) {
        enqueue(&q, i); // The last iteration (101st item) should trigger exit(1)
    }
}

void test_queue_overflow() {
    printf("Running test_queue_overflow (Should print error and exit)...\n");
    // We wrap the crashing function in our fork-asserter
    assert_program_exits(trigger_overflow);
    printf("-> Passed! (Confirmed process exited with code 1)\n\n");
}

// This function is MEANT to crash the process
void trigger_underflow() {
    queue q;
    init_queue(&q);
    dequeue(&q); // Dequeueing from empty queue should trigger exit(1)
}

void test_queue_underflow() {
    printf("Running test_queue_underflow (Should print error and exit)...\n");
    assert_program_exits(trigger_underflow);
    printf("-> Passed! (Confirmed process exited with code 1)\n\n");
}

int main() {
    printf("=== STARTING QUEUE TESTS (WITH EXIT VERIFICATION) ===\n\n");

    test_initialization();
    test_queue_overflow();
    test_queue_underflow();
    test_remove_id_not_found();
    test_remove_front_less_than_rear();
    test_remove_rear_less_than_front();
    test_remove_from_full_queue();
    test_remove_from_front();
    test_remove_from_back();

    printf("=== ALL TESTS PASSED SUCCESSFULLY! ===\n");
    return 0;
}