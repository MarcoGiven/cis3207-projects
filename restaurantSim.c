// 3207_004: Intro to Systems Programming & OS - Marco Given

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdbool.h>
#define MAX_SIZE 100


// Structures for customers and orders
typedef struct {
    int ID;
    pthread_t thread;
    int table_id;
    int order_id;
} Customer;


typedef struct {
    int order_id;
    int customer_id;
} Order;


// Waiting Queue, Order Queue, and completed Queue functions for queue/dequeue
typedef struct {
    int items[MAX_SIZE];
    int front;
    int rear;
} Queue;

void initializeQueue(Queue *q){ 
    q->front = -1;
    q->rear = 0;
}

bool isEmpty(Queue *q) { return (q->front  == q->rear - 1); }
bool isFull(Queue *q) { return (q->rear == MAX_SIZE); }

void enqueue(Queue *q, int value){
    if (isFull(q)) {
        printf("Queue is full\n");
        return;
    }

    q->items[q->rear] = value;
    q->rear++;
}

void dequeue(Queue *q){
    if(isEmpty(q)){
        printf("Queue is empty\n");
        return;
    }
    q->front++;
}
//END QUEUE FUNCTIONS


int main (int argc, char **argv){
    // Initialize waiting queue, order queue, and completed queue
    Queue waiting;
    initializeQueue(&waiting);

    Queue orders;
    initializeQueue(&orders);

    Queue completed;
    initializeQueue(&completed);
}

/*
    Week 1 Deliverables:
    • Data structures for customers, tables and orders
    • Waiting queue , Order queue and completed queue functions for queue/dequeue
    • Main thread, customer thread, waiter thread
    --------------------------------------------
    Week 2 Deliverables and Project completion
    • Event logging (use code from Project 3)
    • Chef thread
    • Waiting queue semaphore, locks/mutexes and condition variable integration
    • Testing with different scenarios
    --------------------------------------------
    Testing Scenarios
    • Low Load: Fewer customers than tables.
    • High Load: Many more customers than tables.
    • Multiple chefs/waiters: Demonstrate concurrency.
    • Stress Test: 100+ customers, random arrivals.
*/