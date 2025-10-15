// 3207_003: Intro To Systems Programming & OS - Marco Given

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>


// System V Message Wrapper Functions START
#define MSG_SIZE 1024

struct order {
    long type; // Message type: 1 for menus, 2 for orders, 3 for completed orders, etc.
    char content[MSG_SIZE];
};

// Wrapper function(Create) - Create a new message queue or obtain the ID of an existing message queue. This call returns an identifier that is used in the remaining APIs.
int create_msgQueue(){
    key_t key = ftok("/tmp", 'A'); // IPC key to identify message queue 
    int msgQueue_id = msgget(key, IPC_CREAT | 0666); // If message queue doesn't exist, create & set permissions to RW (UGO)

    return msgQueue_id;
}


// Use of the time function to use in the activity logging
void time_eventLog(const char *process, const char *event){
    struct timeval tv;
    struct tm local_tm;
    char time_buf[32];
    
    
    gettimeofday(&tv, NULL);                                        // precise time (seconds/microseconds)
    localtime_r(&tv.tv_sec, &local_tm);                             // convert sec to local time [hh:mm:ss.microsec]
    strftime(time_buf, sizeof(time_buf), "%H:%M:%S", &local_tm);    // format time

    long microsec = tv.tv_usec;

    printf("[%s.%ld] %s: %s\n", time_buf, microsec, process, event); 
    // fprintf for event log ?
}



int main (){
    // int qid = msgQ_create();
    srand(916251345);

    time_eventLog("Waiter", "Sent menu to customer 1");
    time_eventLog("Chef", "Completed order for table 2");
    time_eventLog("Customer", "Placed order for table 5");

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
