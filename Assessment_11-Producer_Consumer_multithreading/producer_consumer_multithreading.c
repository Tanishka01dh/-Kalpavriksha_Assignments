#include<stdio.h>
#include<stdlib.h>
#include<pthread.h>

int *buffer;

int front = 0;
int rear = 0;
int count = 0;
int capacity;

int totalConsumed = 0;
long long sum = 0;
int *arr;
int production_done = 0;

pthread_mutex_t mutex;
pthread_cond_t not_full;
pthread_cond_t not_empty;

typedef struct producer{
    int start;
    int end;
}producer;

void initializeBuffer(int size){
    capacity = size;
    buffer = malloc(capacity * sizeof(int));

    if(buffer == NULL){
        printf("Memory allocation failed\n");
        exit(1);
    }
    front = 0;
    rear = 0;
    count = 0;
    pthread_mutex_init(&mutex, NULL);
    pthread_cond_init(&not_full, NULL);
    pthread_cond_init(&not_empty, NULL);
}

void insert(int value){       // fun to insert element into buffer

    pthread_mutex_lock(&mutex);

    while(count == capacity){
        pthread_cond_wait(&not_full, &mutex);
    }

    buffer[rear] = value;
    rear = (rear + 1) % capacity;
    count++;

    pthread_cond_signal(&not_empty);
    pthread_mutex_unlock(&mutex);
}

int removeElement(){

    pthread_mutex_lock(&mutex);
    while(count == 0 && production_done == 0){
        pthread_cond_wait(&not_empty, &mutex);
    }

    if(count == 0 && production_done == 1){
        pthread_mutex_unlock(&mutex);
        return -1;
    }

    int value = buffer[front];
    front = (front + 1) % capacity;
    count--;

    pthread_cond_signal(&not_full);
    pthread_mutex_unlock(&mutex);
    return value;
}

void *produce(void *arg){      // fun of producer thread
    producer *p = (producer *)arg;

    for(int i = p->start; i < p->end; i++){
        insert(arr[i]);
    }
    return NULL;
}

void *consume(void *arg){      // consumer thread fun

    while(1){
        int value = removeElement();

        if(value == -1){
            break;
        }
        pthread_mutex_lock(&mutex);
        totalConsumed++;
        sum = sum + value;
        pthread_mutex_unlock(&mutex);
    }
    return NULL;
}

void destroyBuffer(){

    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&not_full);
    pthread_cond_destroy(&not_empty);
    free(buffer);
}

int main(){

    int N, P, C, S;
    scanf("%d %d %d %d", &N, &P, &C, &S);

    arr = malloc(N * sizeof(int));

    if(arr == NULL){
        printf("Memory allocation failed\n");
        return 1;
    }

    for(int i = 0; i < N; i++){
        scanf("%d", &arr[i]);
    }

    initializeBuffer(S);
    pthread_t producers[10];
    pthread_t consumers[10];
    producer p[10];

    int base = N / P;
    int extra = N % P;
    int start = 0;

    for(int i = 0; i < P; i++){
        p[i].start = start;
        p[i].end = start + base;

        if(i < extra){
            p[i].end++;
        }
        start = p[i].end;
        pthread_create(&producers[i], NULL, produce, &p[i]);
    }

    for(int i = 0; i < C; i++){
        pthread_create(&consumers[i],
                       NULL, consume, NULL);
    }

    for(int i = 0; i < P; i++){
        pthread_join(producers[i], NULL);
    }

    pthread_mutex_lock(&mutex);
    production_done = 1;
    pthread_cond_broadcast(&not_empty);
    pthread_mutex_unlock(&mutex);

    for(int i = 0; i < C; i++){
        pthread_join(consumers[i], NULL);
    }

    printf("Total elements consumed: %d\n", totalConsumed);
    printf("Sum of elements: %lld\n", sum);

    destroyBuffer();
    free(arr);
    return 0;
}

