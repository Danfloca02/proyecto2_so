#include "messageCreation.h"
#include <string.h> // Para strcat

// Función para registrar un mensaje en la consola y en el archivo de log
void log_message(FILE* log_file, int time, int process_id, const char* status) {
    char message[256];
    char process_id_str[10];

    sprintf(process_id_str, "#%d", process_id);
    sprintf(message, "Segundo %d: %s %s", time, process_id_str, status);
    
    // Imprimir en la consola
    printf("%s\n", message);
    
    // Guardar en el archivo de log
    if (log_file != NULL) {
        fprintf(log_file, "%s\n", message);
    }
}
