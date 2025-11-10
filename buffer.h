// LAB REC - struct buf {}

#include <stdbool.h>
#include <pthread.h>
#define WAITING_CAPACITY 100

// to fix error with header file
#pragma once

// * Waiting Queue, Order Queue, and completed Queue functions for queue/dequeue
typedef struct {
    void *items[WAITING_CAPACITY];  // int -> void pointer to any type for different items (customers, order, etc.)
    int front;
    int rear;
    int count;

    pthread_mutex_t lock;       // will use to control access to queue
    pthread_cond_t not_full;    // to signal when queue has space
    pthread_cond_t not_empty;   // to signal when queue contains items

} Queue;

void initializeQueue(Queue *q);
bool isEmpty(Queue *q);
bool isFull(Queue *q);
void enqueue(Queue *q, void *item);
void *dequeue(Queue *q);
void destroy_queue(Queue *q);