#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include "queue.h"
#include "process.h"
#include "messageCreation.h"

Queue* real_time_queue; // Real Time Jobs queue
Queue* user_queues[3];   // Multilevel Queues for User Type Jobs
Queue* waiting_queue;    // Queue for processes waiting for resources

//Semaphores to control queues and resource access
sem_t queue_mutex;
sem_t resource_mutex;

//List of process residing in listaprocesos.in
Process process_dispatcher_list[MAX_PROCESSES];
int num_processes = 0; //Keep track of number of processes read
int next_process_to_dispatch = 0; //Holds the index of process to dispatch

//Available resources 'Impresoras, Scanner, Modem, DVD'
int available_resources[NUM_RESOURCES] = {2, 1, 1, 2};
const int MAX_SYSTEM_RESOURCES[NUM_RESOURCES] = {2, 1, 1, 2}; // Max resources

//Currently running process
Process* running_process = NULL;
int current_time = 0;
int last_process_id = -1;

//Log file where messages will be stored
FILE* log_file;


//Function to read processes in listaprocesos.in line by line
void read_process_list(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        perror("Error al abrir el archivo de lista de procesos");
        exit(EXIT_FAILURE);
    }
    
    char line[256]; //Buffer to parse each line
    while (fgets(line, sizeof(line), file) && num_processes < MAX_PROCESSES) {
        Process p;  //A line represents a process
        p.id = num_processes;   //store id corresponding to the number of processes read
        p.is_running = 0; //Manage process status
        p.start_time = -1; //Manage the second a process starts
        p.current_queue = -1; //Holds the queue index

        int arrival, priority, cpu_time, printers, scanners, modems, dvds;
        //If the number of parameters in line are 7, means the line is complete
        if (sscanf(line, "%d, %d, %d, %d, %d, %d, %d", 
                   &arrival, &priority, &cpu_time, &printers, &scanners, &modems, &dvds) == 7) {

            if (printers > MAX_SYSTEM_RESOURCES[PRINTER] ||
                scanners > MAX_SYSTEM_RESOURCES[SCANNER] ||
                modems > MAX_SYSTEM_RESOURCES[MODEM] ||
                dvds > MAX_SYSTEM_RESOURCES[DVD]) {

                continue; //Continue and won't create the process in line if it require more resources than max existence 
            }

            p.arrival_time = arrival;
            p.priority = priority;
            p.remaining_time = cpu_time;
            p.required_resources[PRINTER] = printers;
            p.required_resources[SCANNER] = scanners;
            p.required_resources[MODEM] = modems;
            p.required_resources[DVD] = dvds;
            
            process_dispatcher_list[num_processes] = p;
            num_processes++;
        }
    }
    fclose(file);
}

//It will check resource specified availability
int are_resources_available(Process* p) {
    sem_wait(&resource_mutex);
    for (int i = 0; i < NUM_RESOURCES; i++) {
        if (available_resources[i] < p->required_resources[i]) {
            sem_post(&resource_mutex);
            return 0; //Not enough resources in one of the required ones
        }
    }
    sem_post(&resource_mutex);
    return 1; //Enough avaialability
}

//Resources allocation, decrease available resources the required ones
void allocate_resources(Process* p) {
    sem_wait(&resource_mutex);
    for (int i = 0; i < NUM_RESOURCES; i++) {
        available_resources[i] -= p->required_resources[i];
    }
    sem_post(&resource_mutex);
}

//Give back the resources held
void free_resources(Process* p) {
    sem_wait(&resource_mutex);
    for (int i = 0; i < NUM_RESOURCES; i++) {
        available_resources[i] += p->required_resources[i];
    }
    sem_post(&resource_mutex);
}

//Thread for handling the dispatcher list, and always run
void* dispatcher_thread(void* arg) {
    while (1) {
        sem_wait(&queue_mutex);
        
        /*Move resources in list to their corresponding queue.
        If the process read arrived before or the same that the current time, the process already arrived and is ready*/
        while (next_process_to_dispatch < num_processes && 
               process_dispatcher_list[next_process_to_dispatch].arrival_time <= current_time) {
            
            Process* p = &process_dispatcher_list[next_process_to_dispatch];
            
            //If the process priority == 0, it is sent to Real-Time queue 
            if (p->priority == 0) {
                p->current_queue = 0;
                enqueue(real_time_queue, p);
                //log_message(log_file, current_time, p->id, "READY (Real-Time)", NULL);
            } else {
                enqueue(waiting_queue, p);
                //log_message(log_file, current_time, p->id, "WAITING (User)", NULL);
            }
            next_process_to_dispatch++;
        }
        
        //Check the waiting queue to sent to the corresponding queue if there are enough resources
        Queue* temp_waiting_queue = create_queue();
        Process* p_waiting = dequeue(waiting_queue); //Take the first one as FIFO
        while (p_waiting != NULL) { //If there are a process waiting
            if (are_resources_available(p_waiting)) { //Check resources availability
                p_waiting->current_queue = p_waiting->priority; //Change the process checked queue index to its priority level queue
                enqueue(user_queues[p_waiting->priority - 1], p_waiting);   //enqueue the process in the users job corresponding queue
                allocate_resources(p_waiting); //Allocate resources to the process
                //log_message(log_file, current_time, p_waiting->id, "READY (User)", NULL);
            } else {
                enqueue(temp_waiting_queue, p_waiting); //If not, take p_waiting process from waiting queue and move it to the temporary waiting queue
            }
            p_waiting = dequeue(waiting_queue); //Remove the process from original waiting queue and keep it in this variable
        }
        free(waiting_queue);
        waiting_queue = temp_waiting_queue; //Update the waiting queue
        
        //Dispatch the next process to the CPU
        if (running_process == NULL) {
            //If real time queue is not empty, get the next one in queue
            if (!is_empty(real_time_queue)) {
                running_process = dequeue(real_time_queue);
            }
            //Check all queues from higher to lower and put the first one found in the highest queue
            else {
                for (int i = 0; i < 3; i++) {
                    if (!is_empty(user_queues[i])) {
                        running_process = dequeue(user_queues[i]);
                        break;
                    }
                }
            }
        }
        
        sem_post(&queue_mutex);
        
        //Check if their are no remaining processes and no running process
        if (running_process == NULL && next_process_to_dispatch >= num_processes && is_empty(waiting_queue)) {
            int all_queues_empty = 1;
            if (!is_empty(real_time_queue)) all_queues_empty = 0;
            for (int i = 0; i < 3; i++) {
                if (!is_empty(user_queues[i])) all_queues_empty = 0;
            }
            if(all_queues_empty) {
                log_message(log_file, current_time, -1, "DISPATCHER ENDS");
                exit(EXIT_SUCCESS);
            }
        }
        
        usleep(1000); //Avoid CPU exhausting
    }
    return NULL;
}

//CPU thread
void* processor_thread(void* arg) {
    while (1) {
        usleep(1000000);
        
        sem_wait(&queue_mutex);
        current_time++;

        //If there is a process already running
        if (running_process != NULL) {
            
            //Print status and store in Log
            if (running_process->start_time == -1) {
                running_process->start_time = current_time; //Update the actual starting time
                log_message(log_file, current_time, running_process->id, "BEGIN");
            } else {
                //If it is not its first burst
                log_message(log_file, current_time, running_process->id, "EXECUTION");
            }

            running_process->remaining_time--; //Decrease its remaining burst time
            
            //If dispatcher max working time exceeds or the process itself ends
            if (current_time - running_process->start_time > 20 || running_process->remaining_time <= 0) {
                log_message(log_file, current_time, running_process->id, "END");
                if (running_process->priority != 0) {
                    free_resources(running_process);    //If it was a User Job, release its allocated resources
                }
                running_process = NULL; //Allow a new process
                last_process_id = -1;
            } 
            //If there is a running process that is a User Job but the arriving one is priority 0
            else if (!is_empty(real_time_queue) && running_process->priority != 0) {
                 log_message(log_file, current_time, running_process->id, "SUSPENSION");
                 
                 //Lower the running process priority for suspension if possible
                 if (running_process->priority < 3) {
                     running_process->priority++;
                     enqueue(user_queues[running_process->priority - 1], running_process);
                 } else {
                     enqueue(user_queues[2], running_process);
                 }
                 running_process = NULL;
            }
            //Quantum management for round robin
            else if (running_process->priority != 0) {
                int quantum_time = 0;
                if (running_process->priority == 1) quantum_time = 3;
                if (running_process->priority == 2) quantum_time = 2;
                if (running_process->priority == 3) quantum_time = 1;
                
                //If quantum expires, suspend and lower its priority
                if ((current_time - running_process->start_time) > 0 && (current_time - running_process->start_time) % quantum_time == 0) {
                    log_message(log_file, current_time, running_process->id, "SUSPENSION");
                    
                    //If there are remaining processes in the same queue
                    if (!is_empty(user_queues[running_process->priority - 1])) {
                        if (running_process->priority < 3) {
                            running_process->priority++;
                            enqueue(user_queues[running_process->priority - 1], running_process);
                        } else {
                            enqueue(user_queues[2], running_process);
                        }
                    } else {
                        //If there are no other ones in the same queue, it remains in it
                        enqueue(user_queues[running_process->priority - 1], running_process);
                    }
                    running_process = NULL;
                }
            }
        }
        
        sem_post(&queue_mutex);
    }
    return NULL;
}

int main(int argc, char* argv[]) {
    
    //Open log file if exists
    log_file = fopen("30871641_30370544_28314837.txt", "w");
    if (log_file == NULL) {
        perror("Error al crear el archivo de log");
        exit(EXIT_FAILURE);
    }

    //Initialize semaphores
    sem_init(&queue_mutex, 0, 1);
    sem_init(&resource_mutex, 0, 1);
    
    //Create queues
    real_time_queue = create_queue();
    waiting_queue = create_queue();
    for (int i = 0; i < 3; i++) {
        user_queues[i] = create_queue();
    }
    
    //Read the processes in listaprocesos.in
    read_process_list(argv[1]);
    
    //Declare threads
    pthread_t disp_thread, proc_thread;
    
    pthread_create(&disp_thread, NULL, dispatcher_thread, NULL);
    pthread_create(&proc_thread, NULL, processor_thread, NULL);
    
    pthread_join(disp_thread, NULL);
    pthread_join(proc_thread, NULL);

    //Clean resources and free memory allocation

    sem_destroy(&queue_mutex);
    sem_destroy(&resource_mutex);
    fclose(log_file);
    
    free(real_time_queue);
    free(waiting_queue);
    for(int i = 0; i < 3; i++) {
        free(user_queues[i]);
    }
    
    return 0;
}
