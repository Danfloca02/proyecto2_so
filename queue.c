#include "queue.h"
#include "process.h"

Queue* create_queue() {
    Queue* q = (Queue*)malloc(sizeof(Queue));
    if (q == NULL) {
        perror("Error al asignar memoria para la cola");
        exit(EXIT_FAILURE);
    }
    q->front = NULL;
    q->rear = NULL;
    q->size = 0;
    return q;
}

//Add a process to the queue rear
void enqueue(Queue* q, Process* p) {
    Node* new_node = (Node*)malloc(sizeof(Node));
    if (new_node == NULL) {
        perror("Error al asignar memoria para el nodo");
        exit(EXIT_FAILURE);
    }
    new_node->process = p;
    new_node->next = NULL;

    if (q->rear == NULL) {
        q->front = new_node;
        q->rear = new_node;
    } else {
        q->rear->next = new_node;
        q->rear = new_node;
    }
    q->size++;
}

//Peek a process from the queue front, and remove it
Process* dequeue(Queue* q) {
    if (is_empty(q)) {
        return NULL;
    }
    Node* temp = q->front;
    Process* p = temp->process;
    //The new front will be the node that was next to the peeked one
    q->front = q->front->next;

    //This check if the queue is empty to free the rear too
    if (q->front == NULL) {
        q->rear = NULL;
    }
    free(temp);
    q->size--;
    return p;
}

//Check if queue is empty
int is_empty(Queue* q) {
    return (q->front == NULL);
}

//Take a process without removing it from the queue
Process* peek(Queue* q) {
    if (is_empty(q)) {
        return NULL;
    }
    return q->front->process;
}
