#include<stdio.h>
#include<stdlib.h>
#include<string.h>

#define READY 1
#define RUNNING 2
#define WAITING 3
#define TERMINATED 4
#define KILLED 5

typedef struct process{
    int pid;
    char name[50];
    int burst_time;
    int io_start_time;
    int io_duration;
    int remaining_time;
    int executed_time;
    int io_remaining;
    int io_started_at;
    int completion_time;
    int waiting_time;
    int state;
    int io_done;
}process;

typedef struct hashNode{
    struct process *pcb;
    struct hashNode *next;
}hashNode;
hashNode **hashmap;
int no_of_process;

typedef struct queueNode{
    struct process *pcb;
    struct queueNode *next;
}queueNode;

typedef struct queue{
    struct queueNode *front;
    struct queueNode *rear;
}queue;
queue readyQueue;
queue waitingQueue;
queue terminatedQueue;

typedef struct killEvent{
    int pid;
    int kill_time;
    int processed;
}killEvent;
killEvent *kill;
int no_of_killEvents;

int hashFunction(int pid){
    return pid % no_of_process;
}

process* createProcess(int pID, char p_name[]){   // function to create a process
    process* newprocess = malloc(sizeof(process));
    if (newprocess == NULL) return NULL ;

    newprocess->pid = pID;
    strcpy(newprocess->name, p_name);
    newprocess-> burst_time = 0 ;
    newprocess-> io_start_time = 0;
    newprocess-> io_duration = 0;
    newprocess-> remaining_time = 0;
    newprocess-> executed_time = 0;
    newprocess-> io_remaining = 0;
    newprocess->io_started_at = -1;
    newprocess-> completion_time = 0;
    newprocess-> waiting_time = 0;
    newprocess-> state = READY;
    newprocess-> io_done = 0;

    return newprocess;
}

process* searchHashMap(int pID){  // fun to search a process in hashmap
    int index = hashFunction(pID);

    hashNode *temp = hashmap[index];

    while(temp != NULL){
        if(temp->pcb->pid == pID){
            return temp->pcb;
        }
        temp = temp->next;
    }
    return NULL;
}

int insertHashMap(process *pcb){      // fun to insert a new process in hashmap
    if(pcb == NULL || searchHashMap(pcb->pid) != NULL){
        return 0;
    }
    int index = hashFunction(pcb->pid);

    hashNode *newNode = malloc(sizeof(hashNode));
    if(newNode == NULL){
        return 0;
    }
    newNode->pcb = pcb;
    newNode->next = hashmap[index];
    hashmap[index] = newNode;

    return 1;
}

void initQueue(queue *q){    
    q->front = NULL;
    q->rear = NULL;
}

int enqueue(queue *q, process *pcb){   // fun to enqueue 

    queueNode *newNode = malloc(sizeof(queueNode));
    if(newNode == NULL){
        printf("Memory allocation failed!\n");
        return 0;
    }
    newNode->pcb = pcb;
    newNode->next = NULL;

    if(q->front == NULL){
        q->front = newNode;
        q->rear = newNode;
    }
    else{
        q->rear->next = newNode;
        q->rear = newNode;
    }
    return 1;
}

process* dequeue(queue *q){   // fun to dequeue

    if(q->front == NULL){
        return NULL;
    }
    queueNode *temp = q->front;
    process *p_ptr = temp->pcb;

    q->front = q->front->next;

    if(q->front == NULL){
        q->rear = NULL;
    }
    free(temp);
    return p_ptr;
}

process* removeProcess(queue *q, int pid){   // fun to remove a process

    queueNode *temp = q->front;
    queueNode *prev = NULL;

    while(temp != NULL){
        if(temp->pcb->pid == pid){
            process *p_ptr = temp->pcb;

            if(prev == NULL){
                q->front = temp->next;
            }
            else{
                prev->next = temp->next;
            }
            if(temp == q->rear){
                q->rear = prev;
            }
            free(temp);
            return p_ptr;
        }
        prev = temp;
        temp = temp->next;
    }
    return NULL;
}

void processKillEvents(int time, process **currentProcess){    //fun to kill a process at a particular time

    for(int i = 0; i < no_of_killEvents; i++){
        if(kill[i].kill_time == time && kill[i].processed == 0){

            int pid = kill[i].pid;
            kill[i].processed = 1;
            process *p = searchHashMap(pid);
            if(p == NULL){
                printf("Time %d: Invalid PID %d in KILL event.\n", time, pid);
                continue;
            }
            if(p->state == TERMINATED || p->state == KILLED){
                printf("Time %d: Process %s is already completed. Cannot kill.\n",
                       time, p->name);
                continue;
            }

            if(*currentProcess != NULL && (*currentProcess)->pid == pid){
                *currentProcess = NULL;
            }
            else if(p->state == READY){
                removeProcess(&readyQueue, pid);
            }
            else if(p->state == WAITING){
                removeProcess(&waitingQueue, pid);
            }

            p->state = KILLED;
            p->completion_time = time;
            enqueue(&terminatedQueue, p);
            printf("Time %d: Process %s (PID %d) was KILLED.\n", time, p->name, pid);
        }
    }
}
int hasPendingKillEvents(){    // if there is any killevent pending after the process is executed
    for(int i = 0; i < no_of_killEvents; i++){
        if(kill[i].processed == 0){
            return 1;
        }
    }
    return 0;
}

int updateIO(int time){     //  fun for i/o updation in the waiting queue, and tranfering p to ready
    queueNode *temp = waitingQueue.front;
    queueNode *prev = NULL;

    while(temp != NULL){
         process *p = temp->pcb;
        if(time <= p->io_started_at){
            prev = temp;
            temp = temp->next;
            continue;
        }

        temp->pcb->io_remaining--;
        if(temp->pcb->io_remaining == 0){
            process *p = temp->pcb;
            queueNode *del = temp;

            if(prev == NULL){
                waitingQueue.front = temp->next;
            }
            else{
                prev->next = temp->next;
            }
            if(temp == waitingQueue.rear){
                waitingQueue.rear = prev;
            }
            temp = temp->next;
            free(del);

            p->state = READY;
            if(enqueue(&readyQueue, p) == 0){
                printf("Ready Queue insertion failed!\n");
                return 0;
            }

            printf("Time %d: Process %s completed I/O and returned to Ready Queue.\n", time, p->name);
        }
        else{
            prev = temp;
            temp = temp->next;
        }
    }
    return 1;
}

void runScheduler(){     // fun for running the process scheduler
    int time = 0;
    process *currentProcess = NULL;

     while(currentProcess != NULL || readyQueue.front != NULL || waitingQueue.front != NULL
           || hasPendingKillEvents()) {
       
        processKillEvents(time, &currentProcess);  

        if(updateIO(time) == 0){
            printf("I/O updation failed!\n");
            return;
        }  
  
        if(currentProcess == NULL && readyQueue.front != NULL){     // if cpu is free

            currentProcess = dequeue(&readyQueue);
            if(currentProcess != NULL){
                currentProcess->state = RUNNING;
                printf("\nTime %d: Process %s started/resumed execution.\n", time, currentProcess->name);
            }
        }

        queueNode *temp = readyQueue.front;   // updating waiting time in ready
        while(temp != NULL){
            temp->pcb->waiting_time++;
            temp = temp->next;
        }

        if(currentProcess != NULL){      

            currentProcess->remaining_time--;
            currentProcess->executed_time++;
            printf("Time %d: Process %s executing. Remaining time = %d\n", time, currentProcess->name, currentProcess->remaining_time);
            
            if(currentProcess->remaining_time == 0){     // if process is terminated

                currentProcess->state = TERMINATED;
                currentProcess->completion_time = time + 1;
                enqueue(&terminatedQueue, currentProcess);
                printf("Time %d: Process %s terminated.\n", time+1, currentProcess->name);
                currentProcess = NULL;
            }
            else if(currentProcess->executed_time == currentProcess->io_start_time && currentProcess->io_done == 0
                && currentProcess->io_duration > 0) {      // if process requires i/o
               
                currentProcess->state = WAITING;
                currentProcess->io_done = 1;
                currentProcess->io_remaining = currentProcess->io_duration;
                currentProcess->io_started_at = time + 1;

                if(enqueue( &waitingQueue, currentProcess) == 0){
                    printf("Waiting Queue insertion failed!\n");
                    return;
                }
                printf("Time %d: Process %s moved to Waiting Queue for I/O.\n", time + 1, currentProcess->name);
                currentProcess = NULL;
            }
        }
        time++;
    }
    printf("\nAll processes have completed execution!\n");
    printf("Total simulation time: %d\n", time);
}

void display(){    // fun to display the final process reports

    printf("\n\n-----FINAL PROCESS REPORT ------\n");
    printf("%-8s %-12s %-12s %-18s %-12s %-12s %-12s %-12s\n", "PID", "Name","CPU Burst", "Excecution time", "I/O Time", "Status","Turnaround","Waiting");

    int totalWaitingTime = 0;
    int totalTurnaroundTime = 0;
    int completedProcesses = 0;

    for(int i = 0; i < no_of_process; i++){

        hashNode *temp = hashmap[i];
        while(temp != NULL){

            process *p = temp->pcb;
            char status[15];

            if(p->state == TERMINATED){
                strcpy(status, "TERMINATED");
            }
            else if(p->state == KILLED){
                strcpy(status, "KILLED");
            }
            else{
                strcpy(status, "INCOMPLETE");
            }

            int turnaroundTime = p->completion_time;

            printf("%-8d %-12s %-12d %-18d %-12d %-12s %-12d %-12d\n", p->pid, p->name, p->burst_time, p->executed_time, p->io_duration, status, turnaroundTime, p->waiting_time);

            totalWaitingTime += p->waiting_time;
            totalTurnaroundTime += turnaroundTime;
            completedProcesses++;
            temp = temp->next;
        }
    }
    if(completedProcesses > 0){
        printf("\nAverage Waiting Time: %.2f", (double) totalWaitingTime / completedProcesses);
        printf("\nAverage Turnaround Time: %.2f\n", (double) totalTurnaroundTime / completedProcesses);
    }
    printf("\n------------\n");
}

void freeQueue(queue *q){   // freeing queue
    queueNode *temp = q->front;

    while(q->front != NULL){

        q->front = q->front->next;
        free(temp);
        temp = q->front;
    }
    q->rear = NULL;
}
void cleanupMemory(){      // fun for memory cleanup

    freeQueue(&readyQueue);
    freeQueue(&waitingQueue);
    freeQueue(&terminatedQueue);

    if(hashmap != NULL){

        for(int i = 0; i < no_of_process; i++){
            hashNode *temp = hashmap[i];
            while(temp != NULL){

                hashNode *del = temp;
                temp = temp->next;
                free(del->pcb);
                free(del);
            }
        }
        free(hashmap);
        hashmap = NULL;
    }

    free(kill);
    kill = NULL;
    printf("\nMemory cleanup completed successfully!\n");
}

int main(){

    printf("Enter number of processes: ");
    if(scanf("%d", &no_of_process) != 1 || no_of_process <= 0){
        printf("Invalid number of processes!\n");
        return 1;
    }
    hashmap = calloc(no_of_process, sizeof(hashNode*));
    if(hashmap == NULL){
        printf("Memory allocation failed!\n");
        return 1;
    }

    initQueue(&readyQueue);
    initQueue(&waitingQueue);
    initQueue(&terminatedQueue);

    for(int i = 0; i < no_of_process; i++) {   //process creation
        int pid, burst, io_start, io_duration;
        char name[50];

        printf("\nEnter details of process %d:\n", i+1);
        printf("PID: ");
        scanf("%d", &pid);
        printf("Process name: ");
        scanf("%49s", name);
        printf("Burst time: ");
        scanf("%d", &burst);
        printf("I/O start time: ");
        scanf("%d", &io_start);
        printf("I/O duration: ");
        scanf("%d", &io_duration);

        if(pid <= 0 || burst <= 0 || io_start < 0 || io_duration < 0 || (io_duration > 0 && (io_start <= 0 || io_start >= burst)) 
            || (io_duration == 0 && io_start != 0)) {

            printf("Invalid process details!\n");
            cleanupMemory();
            return 1;
        }

        process *p = createProcess(pid, name);
        if(p == NULL){
            printf("Process creation failed!\n");
            cleanupMemory();
            return 1;
        }
        p->burst_time = burst;
        p->remaining_time = burst;
        p->io_start_time = io_start;
        p->io_duration = io_duration;

        if(insertHashMap(p) == 0){
            printf("HashMap insertion failed or duplicate PID!\n");
            free(p);
            cleanupMemory();
            return 1;
        }
        if(enqueue(&readyQueue, p) == 0){
            printf("Ready Queue insertion failed!\n");
            cleanupMemory();
            return 1;
        }
    }

    printf("\nEnter number of KILL events: ");   //kill events

    if(scanf("%d", &no_of_killEvents) != 1 || no_of_killEvents < 0){
        printf("Invalid number of KILL events!\n");
        return 1;
    }

    if(no_of_killEvents > 0){

        kill = malloc(no_of_killEvents * sizeof(killEvent));
        if(kill == NULL){
            printf("Memory allocation failed!\n");
            cleanupMemory();
            return 1;
        }

        for(int i = 0; i < no_of_killEvents; i++){
            printf("enter as-> (KILL PID TIME) : ");
            char command[10];

            if(scanf("%9s %d %d", command, &kill[i].pid, &kill[i].kill_time) != 3){
                printf("Invalid KILL event input!\n");
                cleanupMemory();
                return 1;
            }

            if(strcmp(command, "KILL") != 0 || kill[i].kill_time < 0){
                printf("Invalid KILL event!\n");
                cleanupMemory();
                return 1;
            }
            kill[i].processed = 0;
        }
    }
    
    runScheduler();
    display();
    cleanupMemory();

    return 0;
}

