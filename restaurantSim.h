// structs: customer, waiter, order, ect.

#include <stdio.h>
#include <pthread.h>
#include "buffer.h"

#define MAX_CUSTOMERS
#define MAX_WAITERS
#define MAX_ORDERS

// * Data structures for customers, tables and orders
typedef struct {
    int ID;
    pthread_t thread;
    int table_id;
    int order_id;

    // * Customer.cond_meal_ready: Per-customer condition variable for meal delivery.
    pthread_cond_t cond_meal_ready;
    pthread_mutex_t meal_lock;
    bool meal_ready;
} Customer;

typedef struct {
    int order_id;
    int customer_id;
} Order;

typedef struct {
    int ID;
    bool occupied;
    int customer_id;
} Table;

void *customer_thread(void *arg);
void *waiter_thread(void *arg);
void *chef_thread(void *arg);
