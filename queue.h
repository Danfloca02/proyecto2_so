#ifndef QUEUE_H
#define QUEUE_H

#include <stdio.h>
#include <stdlib.h>
#include "process.h"

typedef struct Node {
    Process* process;      //Pointer to the process that represent the node payload
    struct Node* next;     //Pointer to the next one in queue
} Node;

//Structure to keep track of node front and rear
typedef struct Queue {
    Node* front;           
    Node* rear;         
    int size;       
} Queue;

//Queue methods declaration
Queue* create_queue();
void enqueue(Queue* q, Process* p);
Process* dequeue(Queue* q);
int is_empty(Queue* q);
Process* peek(Queue* q);

#endif // QUEUE_H
