// 3207_004: Intro to Systems Programming & OS - Marco Given

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdbool.h>
#include <time.h>
#include <sys/time.h>


// LAB RECOMMENDED -- separate into diff files
#include "buffer.h" // queue structure and functions
#include "restaurantSim.h" // customer, table, & order structs

// * Global - Shared Resources
#define WAITING_CAPACITY 100
#define NUM_TABLES 10

sem_t tables_sem;
Table tables[NUM_TABLES];
int next_order_id = 1;
Queue waiting;
Queue orders;
Queue completed;

// to fix logs printing on same line overlap
pthread_mutex_t print_lock = PTHREAD_MUTEX_INITIALIZER;
void timeStamp();
void log_event(const char *msg);


// * Main thread, customer thread, waiter thread
void *customer_thread(void *arg){
    // * 1. Customers arrive
    Customer *c = (Customer*) arg;
    char msg[128];
    sprintf(msg, "[Customer %d] arrives ", c->ID);
    log_event(msg);

    //* 2. Customers enqueue themselves into a bounded waiting queue (fixed-size circular array)
    enqueue(&waiting, c);
    sprintf(msg, "[Customer %d] waiting in queue ", c->ID);
    log_event(msg);

    
    // * 3. Eat food

    // Wait for signal from waiter that food is ready
    pthread_mutex_lock(&c->meal_lock);
    while(!c->meal_ready){
        pthread_cond_wait(&c->cond_meal_ready, &c->meal_lock);
    }
    pthread_mutex_unlock(&c->meal_lock);
    
    sprintf(msg, "[Customer %d] eats food ", c->ID);
    log_event(msg);
    sleep(2); // eating time
    
    // * 4. Leave 
    sprintf(msg, "[Customer %d] left ", c->ID);
    log_event(msg);

    return NULL;
}

void *waiter_thread(void *arg){
    int waiter_id = *((int*) arg);

    while(1) {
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
       char msg[128];
       sprintf(msg, "[Waiter %d] seated customer %d at table %d ", waiter_id, c->ID, c->table_id);
       log_event(msg);

       // * 3. Take Orders
       Order *o = malloc(sizeof(Order));
       o->order_id = next_order_id++;
       o->customer_id = c->ID;

       enqueue(&orders, o);
       sprintf(msg, "[Waiter %d] took order #%d from customer %d ", waiter_id, o->order_id, c->ID);
       log_event(msg);

       // wait for order completion
       Order *done = NULL;
       while(1){
            done = (Order*) dequeue(&completed);
            if (done == NULL) { continue; }
            if(done->customer_id == c->ID){
                break;
            } else {
                enqueue(&completed, done);
            }
       }

       // * 4. Deliver Meals
       pthread_mutex_lock(&c->meal_lock);
       c->meal_ready = true;
       pthread_cond_signal(&c->cond_meal_ready);
       pthread_mutex_unlock(&c->meal_lock);


       sprintf(msg, "[Waiter %d] delivered order #%d to customer %d ", waiter_id, o->order_id, c->ID);
       log_event(msg);

       // Customer leaves -> Reset table to be seated again
       tables[assignedTable].occupied = false;
       tables[assignedTable].customer_id = -1;
       sem_post(&tables_sem);

       sprintf(msg, "[Waiter %d] customer %d left, table %d now free ", waiter_id, c->ID, tables[assignedTable].ID);
       log_event(msg);
       free(done); // free finished order
    }
    return NULL;
}

void *chef_thread(void *arg){
    int chef_id = *((int*) arg);
    char msg[128];

    // * 1. Prepare Orders
    while(1){
        // take order off 'orders' queue 
        Order *o = (Order*) dequeue(&orders);
        if (o == NULL) { continue; }

        sprintf(msg, "[Chef %d] cooking order #%d for customer %d ", chef_id, o->order_id, o->customer_id);
        log_event(msg);

        // * 2. Simulate food preparation -- delay random 1-5 sec
        sleep((rand() % 5) + 1);

        // * 3. Push to completed queue
        enqueue(&completed, o);
        sprintf(msg, "[Chef %d] completed order #%d ", chef_id, o->order_id);
        log_event(msg);
    }
    return NULL;
}


// CODE FROM PROJECT 3 FOR TIMESTAMP FUNCTION
void timeStamp(){
    struct timeval tv; 
    struct tm local_tm;
    char time_buf[32];

    gettimeofday(&tv, NULL);                                        // precise time (seconds/microseconds)
    localtime_r(&tv.tv_sec, &local_tm);                             // convert sec to local time [hh:mm:ss.microsec]
    strftime(time_buf, sizeof(time_buf), "%H:%M:%S", &local_tm);    // format time
    long microsec = tv.tv_usec;

    printf("[%s.%06ld]\n", time_buf, microsec); 
}

// Fix event logs printing on same line at same time - ATOMIC print log
void log_event(const char *msg){
    pthread_mutex_lock(&print_lock);
    printf("%s ", msg);
    timeStamp();
    fflush(stdout);
    pthread_mutex_unlock(&print_lock);
}



int main (int argc, char *argv[]){
    // Run parameters
    srand(atoi(argv[1]));
    int num_customers = atoi(argv[2]);
    int num_waiters = atoi(argv[3]);
    int num_chefs = atoi(argv[4]);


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
    pthread_t chefThreads[num_chefs];
    int waiterIDs[num_waiters];
    int chefIDs[num_chefs];


    // WAITER FIRST
    for(int i = 0; i < num_waiters; i++){
        waiterIDs[i] = i + 1;
        pthread_create(&waiterThreads[i], NULL, waiter_thread, &waiterIDs[i]);
    }

    for(int i = 0; i < num_chefs; i++){
        chefIDs[i] = i + 1;
        pthread_create(&chefThreads[i], NULL, chef_thread, &chefIDs[i]);
        // Detach -- separate a newly created thread from its parent thread, allowing it to execute independently and clean up its own resources upon termination
        // help fix frozen not ending after customer left
        pthread_detach(chefThreads[i]);
    }

    for(int i = 0; i < num_customers; i++){
        customers[i].ID = i + 1;
        // initialize condition var
        pthread_cond_init(&customers[i].cond_meal_ready, NULL);
        pthread_mutex_init(&customers[i].meal_lock, NULL);
        customers[i].meal_ready = false; 

        // Add delay for random arrivals -- miliseconds 
        useconds_t delay = (rand() % 4000000); // 4 seconds
        usleep(delay);


        pthread_create(&customerThreads[i], NULL, customer_thread, &customers[i]);
    }


    // JOIN THREADS

    // Wait for all customers to finish 
    for(int i = 0; i < num_customers; i++){ pthread_join(customerThreads[i], NULL); }

    // wake up & join waiter threads -- fix program freeze at end problem
    pthread_cond_broadcast(&waiting.not_empty);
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