
#ifndef QUEUE_H
#define QUEUE_H

#include "process.h"

typedef struct {
    int items[MAX_PROCESSES];
    int front;
    int rear;
    int size;
} Queue;

void initialize_queue(Queue *q);

int is_queue_empty(const Queue *q);

int is_queue_full(const Queue *q);

int enqueue(Queue *q, int process_index);

int enqueue_front(Queue *q, int process_index);

int dequeue(Queue *q);

#endif
