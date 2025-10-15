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


// System V Message Wrapper Functions START
#define MSG_SIZE 1024
void timeStamp();

struct order {
    long type; // Message type: 1 for menus, 2 for orders, 3 for completed orders, etc.
    char content[MSG_SIZE];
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

// Complete the Waiter Process Functionality
void waiter_process(int qid, int num_customers) {
    // After initialization, sends a message with ID “menu” to each of the customer processes
    for (int i = 0; i < num_customers; i++){
        struct order m = {.type = 1};      // type = 1 (menu)
        snprintf(m.content, MSG_SIZE, "menu");
        send_msg(qid, &m);
        printf("Waiter %d: sent MENU", getpid()); 
        timeStamp();
    }

    // then enters a loop
    while(1){
        struct order done = {0};
        receive_msg(qid, 3, &done); // Performs a message receive request for a message of ID “order-complete” (type = 3)
        printf("Waiter %d: received completed-order \"%s\"", getpid(), done.content);
        timeStamp();

        sleep(2); // Waiter delays for 2 seconds - representing delivery of the order and customer completing the meal

        // Waiter sends message with ID "menu" to message queue
        struct order m = {.type = 1};      // type = 1 (menu)
        snprintf(m.content, MSG_SIZE, "menu");
        send_msg(qid, &m);
        printf("Waiter %d: sent MENU\n", getpid()); 
        timeStamp();
    }
}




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
    
    pid_t waiter = fork();
    if (waiter < 0){ 
        perror("fork waiter"); 
        msgctl(qid, IPC_RMID, NULL); 
        return 1; 
    }
    if (waiter == 0) {
        waiter_process(qid, num_customers);
        _exit(0);
    }


   // wait to see waiter logs
    sleep(5);

    // Force kill
    kill(waiter, SIGTERM);

    // remove message queue
    if (msgctl(qid, IPC_RMID, NULL) == -1) {
        perror("msgctl IPC_RMID");
        return -1;
    }
    // Clean up to prevent error w/ existing suspended message queue
    // if (remove_msgQueue(qid) == -1) {
    //    perror("remove_msgQueue");
    //    return 1;
    //}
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
*/
