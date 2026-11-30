#include<stdio.h>
#include <stdlib.h>
#include<string.h>

typedef struct QueueNode{
    int key;
    char*data;
    struct QueueNode* prev;
    struct QueueNode* next;
}QueueNode;
typedef struct HashMap {
    int key;
    QueueNode *node;
    struct HashMap *next;
} HashMapNode;
typedef struct cache{
    int capacity;
    int size;
    HashMapNode** map;
    QueueNode* MRU;
    QueueNode*LRU;
}cacheNode;

QueueNode* createNode(int k, char *str){    // fun to create node in queue
    QueueNode* newnode = malloc(sizeof(QueueNode));
    if (newnode ==NULL){
        printf("newnode allocation failed\n");
        return NULL;
    }

    newnode->key = k;
    newnode->data = malloc(strlen(str) + 1);
    if(newnode->data == NULL){
        printf("data allocation failed\n");
        free(newnode);
        return NULL;
    }
    strcpy(newnode->data, str);

    newnode->prev = NULL;
    newnode->next = NULL;

    return newnode;
}

cacheNode* createCache(int capacity){     //function to initialise the cache
    if(capacity <= 0){
        printf("Invalid capacity\n");
        return NULL;
    }

    cacheNode* newcache = malloc(sizeof(cacheNode));
    if(newcache == NULL){
        printf("cache allocation failed\n");
        return NULL;
    }

    newcache->capacity = capacity;
    newcache->size = 0;
    newcache->MRU = NULL;
    newcache->LRU = NULL;
    newcache->map = calloc(1000, sizeof(HashMapNode*));

    if(newcache->map == NULL){
        printf("HashMap allocation failed\n");
        free(newcache);
        return NULL;
    }
    return newcache;
}

QueueNode* findNode(cacheNode *c, int key){    //function to find a node in queue
    int index = key % 1000;
    HashMapNode *temp = c->map[index];

    while(temp != NULL){
        if(temp->key == key){
            return temp->node;
        }
        temp = temp->next;
    }
    return NULL;
}

void removeNode(cacheNode *c, QueueNode *node){   //function to remove a node in queue
    if(node == c->MRU){
        c->MRU = node->next;
    }
    if(node == c->LRU){
        c->LRU = node->prev;
    }

    if(node->prev != NULL){
        node->prev->next = node->next;
    }
    if(node->next != NULL){
        node->next->prev = node->prev;
    }

    node->prev = NULL;
    node->next = NULL;
}
void addToFront(cacheNode *c, QueueNode *node){   //function to add the node in front of queue
    if(c->MRU == NULL){
        c->MRU = node;
        c->LRU = node;
        return;
    }
    node->next = c->MRU;
    c->MRU->prev = node;
    c->MRU = node;
}

char* get(cacheNode *c, int key){   // function to get a node's value
    QueueNode* node = findNode(c, key);
    if(node == NULL){
        return NULL;
    }

    if(node == c->MRU){     // updated node as MRU
        return node->data;
    }
    removeNode(c, node);
    addToFront(c, node);

    return node->data;
}

void removeFromHashMap(cacheNode *c, int key){  // function to remove a node from the hashmap list
    int index = key % 1000;
    HashMapNode *temp = c->map[index];
    HashMapNode *prev = NULL;

    while(temp != NULL){
        if(temp->key == key){

            if(prev == NULL){
                c->map[index] = temp->next; }
            else{
                prev->next = temp->next;
            }
            free(temp);
            return;
        }
        prev = temp;
        temp = temp->next;
    }
}

void put(cacheNode *c, int key, char *data){      // function to update or insert new node 

    QueueNode *node = findNode(c, key);      //updating existing node
    if(node != NULL){
        char *newdata = malloc(strlen(data) + 1);
        if(newdata == NULL){
            printf("data allocation failed\n");
            return;
        }
        strcpy(newdata, data);
        free(node->data);
        node->data = newdata;

        if(node == c->MRU){     
        return ;
        }
        removeNode(c, node);
        addToFront(c, node);
        return;
    }

    int index = key % 1000;      //creating new node

    HashMapNode *newmapnode = malloc(sizeof(HashMapNode));
    if(newmapnode == NULL){
        printf("HashMap node allocation failed\n");
        return;
    }
    QueueNode *newnode = createNode(key, data);
    if(newnode == NULL){
        free(newmapnode);
        return;
    }

    newmapnode->key = key;
    newmapnode->node = newnode;
    newmapnode->next = c->map[index];
    c->map[index] = newmapnode;

    addToFront(c, newnode);
    c->size++;

    if(c->size > c->capacity){
        QueueNode *temp = c->LRU;

        removeNode(c, temp);
        removeFromHashMap(c, temp->key);

        free(temp->data);
        free(temp);
        c->size--;
    }
}
void freeCache(cacheNode *c) {
    if (c == NULL) {
        return;
    }
    QueueNode *temp = c->MRU;
    while (temp != NULL) {
        QueueNode *next = temp->next;
        free(temp->data);
        free(temp);
        temp = next;
    }
    for (int i = 0; i < 1000; i++) {
        HashMapNode *temp = c->map[i];
        while (temp != NULL) {
            HashMapNode *next = temp->next;
            free(temp);
            temp = next;
        }
    }
    free(c->map);
    free(c);
}

int main(){
    int capacity;
    int choice;
    int key;
    char command[20];
    char data[256];
    cacheNode *c = NULL;

    printf("\n---LRU Cache Implementation--\n");
    
    while (scanf("%19s", command) == 1) {

    if (strcmp(command, "createCache") == 0) {
        scanf("%d", &capacity);
        c = createCache(capacity);
    }
    else if (strcmp(command, "put") == 0) {
        scanf("%d %255s", &key, data);
        if (c != NULL) {
            put(c, key, data); }
    }
    else if (strcmp(command, "get") == 0) {
        scanf("%d", &key);
        if (c != NULL) {
            char *result = get(c, key);

            if (result != NULL) {
                printf("%s\n", result); }
            else {
                printf("NULL\n"); }
        }
        else printf("NULL\n");
    }
    else if (strcmp(command, "exit") == 0) {
        freeCache(c);
        c = NULL;
        break;
        }
    }
    return 0;
}

