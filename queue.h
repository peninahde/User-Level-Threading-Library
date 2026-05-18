#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_THREAD_NUM 100

typedef struct {
    int items[MAX_THREAD_NUM];
    int front_idx;
    int rear_idx;
    int size;
} queue;

void init_queue(queue q);

void enqueue(queue q, int id);

int dequeue(queue q);