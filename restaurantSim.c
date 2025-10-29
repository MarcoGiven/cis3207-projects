// 3207_004: Intro to Systems Programming & OS - Marco Given

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdbool.h>

// LAB RECOMMENDED 
#include "buffer.h"
#include "restaurantSim.h"

// * Global - Shared Resources
#define MAX_SIZE 100
#define NUM_TABLES 3

sem_t tables_sem;
Table tables[NUM_TABLES];
int next_order_id = 1;
Queue waiting;
Queue orders;
Queue completed;


// * Main thread, customer thread, waiter thread
void *customer_thread(void *arg){
    // * 1. Customers arrive
    Customer *c = (Customer*) arg;
    printf("[Customer %d] arrives\n", c->ID);

    //* 2. Customers enqueue themselves into a bounded waiting queue (fixed-size circular array)
    enqueue(&waiting, c);
    printf("[Customer %d] waiting in queue\n", c->ID);

    // finish next week -> signals and such
    // * 3. Eat
    

    // * 4. Leave 
    // sleep(10);
    // printf("[Customer %d] left\n", c->ID);
    return NULL;
}

void *waiter_thread(void *arg){
    int waiter_id = *((int*) arg);

    while(!isEmpty(&waiting)) {
        // * 1. Waiters dequeue customers from waiting queue
       Customer *c = (Customer*) dequeue(&waiting);
       if(c == NULL) { break; }

       // * 2. Seat Them (acquiring a table semaphore)
       sem_wait(&tables_sem);
       
       int assignedTable = -1;
       for (int i = 0; i < NUM_TABLES; i++){
            if(!tables[i].occupied) {
                tables[i].occupied = true;
                tables[i].customer_id = c->ID;

                c->table_id = tables[i].ID;
                assignedTable = i;
                break;
            }
       }    
       printf("[Waiter %d] seated customer %d at table %d\n", waiter_id, c->ID, c->table_id);

       // * 3. Take Orders
       Order *o = malloc(sizeof(Order));
       o->order_id = next_order_id++;
       o->customer_id = c->ID;

       enqueue(&orders, o);
       printf("[Waiter %d] took order #%d from customer %d\n", waiter_id, o->order_id, c->ID);

       // * 4. Deliver Meals
       sleep(3); // deliver and cook order simulate for now
       enqueue(&completed, o);
       printf("[Waiter %d] delivered order #%d to customer %d\n", waiter_id, o->order_id, c->ID);
       sleep(3); // customer eating simulate for now

       // Customer leaves -> Reset table to be seated again
       tables[assignedTable].occupied = false;
       tables[assignedTable].customer_id = -1;
       sem_post(&tables_sem);

       printf("[Waiter %d] customer %d left, table %d now free\n", waiter_id, c->ID, tables[assignedTable].ID);
    }

    printf("[Waiter %d] all customers have been served\n", waiter_id);
    return NULL;
}

int main (int argc, char *argv[]){
    // Run parameters
    srand(atoi(argv[1]));
    int num_customers = atoi(argv[2]);
    int num_waiters = atoi(argv[3]);


    // Initialize waiting queue, order queue, and completed queue
    initializeQueue(&waiting);
    initializeQueue(&orders);
    initializeQueue(&completed);

    // Initialize restaurant tables
    sem_init(&tables_sem, 0, NUM_TABLES);
    for (int i = 0; i < NUM_TABLES; i++){
        tables[i].ID = i + 1;
        tables[i].occupied = false;
        tables[i].customer_id = -1;
    }
    

    printf("Simulation starting with seed=%d, customers=%d, waiters=%d\n", atoi(argv[1]), num_customers, num_waiters);

    // CREATE THREADS
    Customer customers[num_customers];
    pthread_t customerThreads[num_customers];
    pthread_t waiterThreads[num_waiters];
    int waiterIDs[num_waiters];

    for(int i = 0; i < num_customers; i++){
        customers[i].ID = i + 1;
        pthread_create(&customerThreads[i], NULL, customer_thread, &customers[i]);
    }

    for(int i = 0; i < num_waiters; i++){
        waiterIDs[i] = i + 1;
        pthread_create(&waiterThreads[i], NULL, waiter_thread, &waiterIDs[i]);
    }


    // JOIN THREADS
    for(int i = 0; i < num_customers; i++){ pthread_join(customerThreads[i], NULL); }
    for(int i = 0; i < num_waiters; i++){ pthread_join(waiterThreads[i], NULL); }


    sem_destroy(&tables_sem);
    printf("\nComplete\n");
    return 0;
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