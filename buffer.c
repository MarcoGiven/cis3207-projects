// LAB RECOMMENDED 
// Queue Implementation

/*
    add customer (struct b, c)
        b.c++;
        b.///[?];
    gcc .... buffer.c restaurantSim.c -pthread -Wall -Werror
*/ 

#include <stdio.h>
#include "buffer.h"


// Queue functions based on geeks4geeks queue data structs
void initializeQueue(Queue *q){ 
    q->front = 0;
    q->rear = 0;
    q->count = 0;

    // Added from queue structure
    pthread_mutex_init(&q->lock, NULL);     // control access to queue
    pthread_cond_init(&q->not_full, NULL);  // signal when queue has space
    pthread_cond_init(&q->not_empty, NULL); // signal when queue has items
}

bool isEmpty(Queue *q) { return (q->count == 0); }
bool isFull(Queue *q) { return (q->count == WAITING_CAPACITY); }

void enqueue(Queue *q, void *item){
    // acquire lock -- only one thread can add to queue at a time
    pthread_mutex_lock(&q->lock);

    // if queue is full wait for space
    while(isFull(q)){
        pthread_cond_wait(&q->not_full, &q->lock);
    }

    q->items[q->rear] = item;
    q->rear = (q->rear + 1) % WAITING_CAPACITY; // FOR CIRCULAR QUEUE -> when rear = WAITING_CAPACITY - 1, go back to index 0
    q->count++;

    // signal item added to queue and let go of lock so other thread can add
    pthread_cond_signal(&q->not_empty);
    pthread_mutex_unlock(&q->lock);
}

void *dequeue(Queue *q){
    // acquire lock -- only one can modify queue at time
    pthread_mutex_lock(&q->lock);

    // if queue empty wait until not empty
    while(isEmpty(q)){
        pthread_cond_wait(&q->not_empty, &q->lock);

        if (isEmpty(q)) {
            pthread_mutex_unlock(&q->lock);
            return NULL;
        }
    }

    void *item = q->items[q->front];
    q->front = (q->front + 1) % WAITING_CAPACITY; // same for circular queue
    q->count--;

    // signal queue has space and release lock
    pthread_cond_signal(&q->not_full);
    pthread_mutex_unlock(&q->lock);

    return item;
}


//END QUEUE FUNCTIONS