CC = gcc
CFLAGS = -Wall -pthread

# Archivos de cabecera
HEADERS = queue.h process.h messageCreation.h

# Archivos fuente
SOURCES = dispatcher.c queue.c messageCreation.c

# Archivo ejecutable
EXECUTABLE = despachador

# Regla por defecto para compilar todo
all: $(EXECUTABLE)

# Regla para enlazar el ejecutable
$(EXECUTABLE): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(SOURCES) -o $(EXECUTABLE)

# Regla para limpiar los archivos compilados
clean:
	rm -f $(EXECUTABLE)
