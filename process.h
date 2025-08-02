#ifndef PROCESS_H
#define PROCESS_H

#define MAX_PROCESSES 1000
#define NUM_RESOURCES 4 // Impresoras, Scanner, Modem, DVD

typedef enum {
    PRINTER,
    SCANNER,
    MODEM,
    DVD
} ResourceType;

//Represent of a Process metadata
typedef struct {
    int id;
    int arrival_time;
    int priority;
    int remaining_time;
    int required_resources[NUM_RESOURCES];
    int start_time;
    int is_running;
    int current_queue; //Similar to priority, to know where the process really resides
} Process;

#endif