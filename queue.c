#include "queue.h"

void init_queue(queue q) {
    for (int i = 0; i < MAX_THREAD_NUM; i++) {
        q.items[0] = -1;
    }
    q.front_idx = -1;
    q.rear_idx = 0;
    q.size = 0;
}

void enqueue(queue q, int id) {
    q.size++;
    if (q.front_idx == -1) {
        q.front_idx = 0;
    }
    if (q.rear_idx >= MAX_THREAD_NUM) {
        if (q.front_idx == 0) {
            fprintf(stderr, "system error: Queue ran out of space");
            exit(1);
        }
        q.items[0] = id;
        q.rear_idx = 1;
    } else {
        q.items[q.rear_idx++] = id;
    }
}

int dequeue(queue q) {
    if (q.size == 0) {
        fprintf(stderr, "system error: Tried to dequeue from an empty queue.");
        exit(1);
    }
    int ret = q.items[q.front_idx++];
    if (q.front_idx >= MAX_THREAD_NUM) {
        q.front_idx = 0;
    }
    q.size--;
    return ret;
}