
#include "../include/queue.h"

void initialize_queue(Queue *q) {
    q->front = 0;
    q->rear = 0;
    q->size = 0;
}

int is_queue_empty(const Queue *q) {
    return q->size == 0;
}

int is_queue_full(const Queue *q) {
    return q->size == MAX_PROCESSES;
}

// Insert at rear
int enqueue(Queue *q, int process_index) {

    if (is_queue_full(q))
        return 0;

    q->items[q->rear] = process_index;

    q->rear = (q->rear + 1) % MAX_PROCESSES;

    q->size++;

    return 1;
}

// Insert at front
int enqueue_front(Queue *q, int process_index) {

    if (is_queue_full(q))
        return 0;

    q->front = (q->front - 1 + MAX_PROCESSES)
               % MAX_PROCESSES;

    q->items[q->front] = process_index;

    q->size++;

    return 1;
}

// Remove from front
int dequeue(Queue *q) {

    if (is_queue_empty(q))
        return -1;

    int process_index = q->items[q->front];

    q->front = (q->front + 1) % MAX_PROCESSES;

    q->size--;

    return process_index;
}
