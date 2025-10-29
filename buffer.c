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



void initializeQueue(Queue *q){ 
    q->front = 0;
    q->rear = 0;
    q->count = 0;
}

bool isEmpty(Queue *q) { return (q->count == 0); }
bool isFull(Queue *q) { return (q->count == MAX_SIZE); }

void enqueue(Queue *q, void *item){
    if (isFull(q)) {
        printf("Queue is full, cannot enqueue\n");
        return;
    }

    q->items[q->rear] = item;
    q->rear = (q->rear + 1) % MAX_SIZE; // FOR CIRCULAR QUEUE -> when rear = MAX_SIZE - 1, go back to index 0
    q->count++;
}

void *dequeue(Queue *q){
    if(isEmpty(q)){
        printf("Queue is empty\n");
        return NULL;
    }
    void *item = q->items[q->front];
    q->front = (q->front + 1) % MAX_SIZE; // same for circular queue
    q->count--;
    return item;
}
//END QUEUE FUNCTIONS