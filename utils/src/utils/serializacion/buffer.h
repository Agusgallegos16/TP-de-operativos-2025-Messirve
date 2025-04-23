#ifndef UTILS_HELLO_H_
#define UTILS_HELLO_H_

#include <stdlib.h>
#include <stdio.h>
#include <commons/log.h>
#include <commons/string.h>
#include <commons/config.h>
#include <commons/collections/list.h>
#include <commons/collections/dictionary.h>
#include <commons/collections/queue.h>
#include <commons/bitarray.h>
#include <commons/temporal.h>
#include <commons/process.h>
#include <commons/memory.h>
#include <commons/error.h>
#include <commons/txt.h>
#include <commons/log.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <utils/protocols/protocolo.h>

typedef struct {
    uint32_t size; // Tamaño 
    uint32_t offset; // Desplazamiento dentro del payload
    void* stream; // Payload
} t_buffer;

t_buffer *buffer_create(uint32_t size);

void buffer_destroy(t_buffer *buffer);

void buffer_add(t_buffer *self, void *streamToAdd, int size);

t_buffer *buffer_read(t_buffer *self, void *dest, int size);

void buffer_add_string(t_buffer *self, char *stringToAdd);

char *buffer_read_string(t_buffer *self);



#endif