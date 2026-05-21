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

/**
 * initializes the queue with max size MAX_THREAD_NUM (100)
 */
void init_queue(queue* q);

/**
 * Adds an element to the end of the queue
 * 
 * @param q The queue
 * @param id The value to be added to the queue
 * 
 * @return None
 */
void enqueue(queue* q, int id);

/**
 * Removes the first element added to the queue
 * 
 * @param The queue
 * 
 * @return The front element of the queue
 */
int dequeue(queue* q);


/**
 * Removes an element from the queue by its id. If the id is not in the queue, does nothing.
 *
 * @param q The queue
 * @param id The id of the element to be removed

 @return None
 */
void remove_from_queue_by_id(queue* q, int id);
