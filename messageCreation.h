#ifndef MESSAGECREATION_H
#define MESSAGECREATION_H

#include <stdio.h>
#include <time.h>

// Función para registrar un mensaje en la consola y en el archivo de log
void log_message(FILE* log_file, int time, int process_id, const char* status);

#endif // MESSAGECREATION_H
