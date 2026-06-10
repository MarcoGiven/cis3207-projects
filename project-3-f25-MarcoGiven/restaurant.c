// 3207_003: Intro To Systems Programming & OS - Marco Given

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <signal.h>     
#include <sys/wait.h>



#define MSG_SIZE 1024
void timeStamp();

// System V Message Wrapper Functions START
// Message Structure
struct order {
    long type; // Message type: 1 for menus, 2 for orders, 3 for completed orders, etc.
    char content[MSG_SIZE]; //msg text
};

// Messaging Components
// msgget() - Create a new message queue or obtain the ID of an existing message queue. This call returns an identifier that is used in the remaining APIs.
int create_msgQueue(){
    key_t key = ftok("/tmp", 'A'); // IPC key to identify message queue 
    return msgget(key, IPC_CREAT | 0666); // If message queue doesn't exist, create & set permissions to RW (UGO)
}

// msgsnd() - appends a copy of the message pointed to by msgp to the message queue whose identifier is specified by msqid.
int send_msg(int qid, struct order *msg){
    return msgsnd(qid, msg, sizeof(msg->content), 0);
}

// msgrcv() - system call removes a message from the queue specified by msqid and places it in the buffer pointed to by msgp.
int receive_msg(int qid, long type ,struct order *msg){
    return msgrcv(qid, msg, sizeof(msg->content), type, 0);
}

// msgctl() - Immediately remove the message queue, awakening all waiting reader and writer processes
int remove_msgQueue(int qid){
    return msgctl(qid, IPC_RMID, NULL);
}
// Messaging Components END

// Use of the time function to use in the activity logging
void timeStamp(){
    struct timeval tv;
    struct tm local_tm;
    char time_buf[32];
    
    
    gettimeofday(&tv, NULL);                                        // precise time (seconds/microseconds)
    localtime_r(&tv.tv_sec, &local_tm);                             // convert sec to local time [hh:mm:ss.microsec]
    strftime(time_buf, sizeof(time_buf), "%H:%M:%S", &local_tm);    // format time

    long microsec = tv.tv_usec;

    printf("[%s.%06ld]\n", time_buf, microsec); 
    // fprintf for event log ?
}



// Complete the Waiter Process Functionality
void waiter_process(int qid, int num_customers, int orders_per_customer) {
    // After initialization, sends a message with ID “menu” to each of the customer processes
    for (int i = 0; i < num_customers; i++){
        struct order menu = {.type = 1};      // type = 1(menu)
        snprintf(menu.content, MSG_SIZE, "menu");

        if(send_msg(qid, &menu) == -1){
            perror("waiter msgsnd: menu");
            _exit(1);
        }
        printf("Waiter %d: sent MENU", getpid()); 
        timeStamp();
    }


    // then enters a loop - Loop times of total expected orders
    for(int i = 0; i < num_customers * orders_per_customer; i++){
        struct order order_complete = {0};

        if(receive_msg(qid, 3, &order_complete) == -1){ // Performs a message receive request for a message of ID “order-complete” (type = 3)
            perror("waiter msgrcv: order-complete");
            _exit(1);
        }
        printf("Waiter %d received COMPLETED-ORDER: \'%s\'", getpid(), order_complete.content);
        timeStamp();

        sleep(2); // Waiter delays for 2 seconds - representing delivery of the order and customer completing the meal

        // Only send if isn't last order - Sends another menu after each completed order except the very last one
        if (i < (num_customers * orders_per_customer) - 1) {
            // Waiter sends message with ID "menu" to message queue
            struct order menu = {.type = 1};      // type = 1(menu)
            snprintf(menu.content, MSG_SIZE, "menu");
            
            if(send_msg(qid, &menu) == -1) {
                perror("Waiter msgsnd: menu");
                _exit(1);
            }
            printf("Waiter %d: sent MENU", getpid()); 
            timeStamp();
        }
        
    }
    _exit(0); // terminate process
}


// Complete the Customer Process Functionality
void customer_process(int qid, int orders_per_customer){
    // After initialization process enters a loop
    for(int i = 0; i < orders_per_customer; i++){
        
        struct order menu = {0};
        
        // Performs message receive waiting for a message with ID “menu”
        if(receive_msg(qid, 1, &menu) == -1){
            perror("customer msgrcv: menu");
            _exit(1);
        }
        printf("Customer %d got MENU ", getpid());
        timeStamp();

        sleep(1); // Delay 1 second (Deciding on order)

        // Sends a message with ID “order” to the message queue
        struct order order = {.type = 2}; //type = 2(order)
        snprintf(order.content, MSG_SIZE, "Order from customer %d", getpid());

        if(send_msg(qid, &order) == -1){
            perror("customer msgsnd: order");
            _exit(1);
        }
        printf("Customer %d placed an ORDER: \'%s\' ", getpid(), order.content);
        timeStamp();

        // Delays a random interval of 2-6 seconds (simulating the wait for food and eating)
        sleep(rand() % (6 - 2 + 1) + 2);
    }
    _exit(0); // terminate process
}


// Complete the Chef Process Functionality
void chef_process(int qid, int chef_id){
    // After initialization, the process enters a loop
    while(1){
        struct order order = {0};
        // Performs a message receive of a message with ID “order”
        if(receive_msg(qid, 2, &order) == -1 ){
            perror("chef msgrcv: order");
            _exit(1);
        }
        
        // Clean exit chefs once all customers are done
        if(strcmp(order.content, "SHUTDOWN") == 0){
            printf("Chef %d shutting down ", chef_id);
            timeStamp();
            _exit(0);
        }

        printf("Chef %d received ORDER: \'%s\' ", chef_id, order.content);
        timeStamp();

        // Delays a random time of 1 - 5 seconds (simulating the preparation of the food order)
        sleep(rand() % (5 - 1 + 1) + 1);

        // Sends a message with ID “order-complete” to the message queue.
        struct order order_complete = {.type = 3}; // type = 3 (order-complete)
        snprintf(order_complete.content, MSG_SIZE, "%s", order.content);

        if(send_msg(qid, &order_complete) == -1){
            perror("chef msgsnd: order-complete");
            _exit(1);
        }
        printf("Chef %d completed ORDER \'%s\' ", chef_id, order_complete.content);
        timeStamp();
    }
}



int main (int argc, char **argv){
    // ./restaurant, <TUID(seed random # generation)>, <# of orders>, <# of customers>, <# chefs>

    if(argc != 5){
        fprintf(stderr, "Wrong number of arguments");
        return 1;
    }

    long tuid = strtol(argv[1], NULL, 10);
    srand(tuid);
    int orders_per_customer = atoi(argv[2]);
    int num_customers = atoi(argv[3]);
    int num_chefs = atoi(argv[4]);


    // Create queue
    int qid = create_msgQueue();
    if (qid == -1) {
        perror("create_msgQueue");
        return 1;
    }

    // Print header
    printf("TUID: %ld, Orders: %d, Customers: %d, Chefs: %d\n", tuid, orders_per_customer, num_customers, num_chefs);
    
    pid_t waiter;
    pid_t customer_pids[num_customers];
    pid_t chef_pids[num_chefs];
    
    waiter = fork();
    if (waiter < 0){ 
        perror("fork waiter"); 
        msgctl(qid, IPC_RMID, NULL); 
        return 1; 
    }
    if (waiter == 0) {
        waiter_process(qid, num_customers, orders_per_customer);
        _exit(0);
    }

    // create customer processes based on num_customers
    for(int i = 0; i < num_customers; i++){
        pid_t customer = fork();
        if(customer < 0){
            perror("fork customer");
            customer_pids[i] = -1;
            continue;
        }
        if (customer == 0){
            customer_process(qid, orders_per_customer);
            _exit(0);
        }
        customer_pids[i] = customer;
    }

    // create chef processes based on num_chefs
    for(int i = 0; i < num_chefs; i++){
        pid_t chef = fork();
        if(chef < 0){
            perror("fork chef");
            chef_pids[i] = -1;
            continue;
        }
        if(chef == 0){
            chef_process(qid, getpid());
            _exit(0);
        }
        chef_pids[i] = chef;
    }

    // Wait for all children processes
    int st;
    for(int i = 0; i < num_customers; i++){
        if(customer_pids[i] > 0){
            waitpid(customer_pids[i], &st, 0);
        }
    }

    // Send shutdown messages to chefs after all customers are done
    struct order shutdown_msg = {.type = 2};
    snprintf(shutdown_msg.content, MSG_SIZE, "SHUTDOWN");
    for (int i = 0; i < num_chefs; i++) {
        send_msg(qid, &shutdown_msg);
    }


    for(int i = 0; i < num_chefs; i++){
        if(chef_pids[i] > 0){
            waitpid(chef_pids[i], &st, 0);
        }
    }
    if(waiter > 0){
        waitpid(waiter, &st, 0);
    }
    

    //Clean up to prevent error w/ existing suspended message queue
    if (remove_msgQueue(qid) == -1) {
       perror("remove_msgQueue");
       return 1;
    }

    return 0;
}



/*
    Week 1 Deliverables
        • Learn to use the System V message functions.
        • Develop use of the time function to use in the activity logging
        • Design the messaging components
        • Design and implement the control and launch of the various processes in the system.
        • Complete the Waiter Process Functionality
    Week 2 Submission
        • Complete the Customer Process Functionality
        • Complete the Chef Process Functionality
        • Implement a solution to shutdown the processes when there are no more customer orders.
        • Test the integrated components in a complete solution.
        • Produce several runs of the project with diLerent parameters (orders, customers, chefs) and save the logs

    To run:
       - ./restaurant, TUID(seed random # generation), # of orders, # of customers, # chefs
       - 5 arguments

    Functions to remember:
        - strtol(): standard library function to convert a string representation of a number into a long int value.
        - atoi(): function is used to convert a character string (null-terminated) to an integer value.
        FOR TROUBLESHOOTING:
            - ipcs -q: See message queues
            - ipcrm -q <msgq_id>: remove message queue
*/
