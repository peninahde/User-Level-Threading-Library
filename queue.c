#include "queue.h"

void init_queue(queue* q) {
    for (int i = 0; i < MAX_THREAD_NUM; i++) {
        q->items[i] = -1;
    }
    q->front_idx = 0;
    q->rear_idx = 0;
    q->size = 0;
}

void enqueue(queue* q, int id) {
    if (q->size >= MAX_THREAD_NUM) {
        fprintf(stderr, "system error: Queue ran out of space\n");
        exit(1);
    }
    q->size++;
    q->items[q->rear_idx] = id;
    q->rear_idx = (q->rear_idx + 1) % MAX_THREAD_NUM;
}

int dequeue(queue* q) {
    if (q->size == 0) {
        fprintf(stderr, "system error: Tried to dequeue from an empty queue.\n");
        exit(1);
    }
    int ret = q->items[q->front_idx];
    q->items[q->front_idx] = -1;
    q->front_idx = (q->front_idx + 1) % MAX_THREAD_NUM;
    q->size--;
    return ret;
}

void remove_from_queue_by_id(queue* q, int id) {
    int current = -1;
    for (int i = q->front_idx; i  < q->front_idx + q->size; i++) {
        if(q->items[i % MAX_THREAD_NUM] == id) {
            current = i % MAX_THREAD_NUM;
            break;
        }
    }
    if (current == -1) {
        return;
    }
    q->size--;
    while (current % MAX_THREAD_NUM != (q->rear_idx - 1 + MAX_THREAD_NUM) % MAX_THREAD_NUM) { //Until the array has finished shifting
        q->items[current % MAX_THREAD_NUM] = q->items[(current + 1) % MAX_THREAD_NUM];
        current++;
    }
    q->items[(q->rear_idx - 1 + MAX_THREAD_NUM) % MAX_THREAD_NUM] = -1; //Mod of - in C is - so add MAX_THREAD_NUM
    q->rear_idx = (q->rear_idx - 1 + MAX_THREAD_NUM) % MAX_THREAD_NUM; 
}