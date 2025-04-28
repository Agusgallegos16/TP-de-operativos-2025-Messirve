#include "buffer.h"

t_buffer *buffer_create(void) 
{
    // Creo y seteo las variables del buffer
    t_buffer *self = malloc(sizeof(*self));
    self->size = 0;
    self->offset = 0;
    self->stream = NULL;
    
    return self;
}

void buffer_destroy (t_buffer *self) 
{
    free(self->stream);
    free(self);

    return;
}

void buffer_add(t_buffer *self, void *streamToAdd, int size) 
{
    // Reservo memoria para alojar el nuevo stream, copio  y actualizo la informacion necesaria
    self->stream = realloc (self->stream, self->size + size);
    memcpy (self->stream + self->size, streamToAdd, size);
    self->size += size;

    return;
}

t_buffer *buffer_read(t_buffer *self, void *dest, int size) 
{
    // Chequeo que me hayan pasado un buffer correctamente
    if (self->stream == NULL || self->size == 0) {
        puts("\e[0;31mbuffer_unpack: Error en el desempaquetado del buffer\e[0m");
        exit(-1);
    }
    
    // Desempaqueto la informacion y actualizo el tamano del buffer
    memcpy(dest, self->stream, size);
    self->size -= size;

    // Copio la proxima informacion a desempaquetar al puntero stream
    // Y reduzco la nueva memoria reservada al nuevo tamanio
    memmove(self->stream, self->stream + size, self->size);
    self->stream = realloc(self->stream, self->size);

    return self;
}

void buffer_add_string(t_buffer *self, char *stringToAdd) 
{
    uint32_t length = strlen(stringToAdd) + 1;
    
    // Empaqueto el tamanio del string
    buffer_add(self, &length, sizeof(length));
    self->stream = realloc(self->stream, self->size + length);
    // Empaqueto el string
    memcpy(self->stream + self->size, stringToAdd, length);
    self->size += length;

    return;
}

char *buffer_read_string(t_buffer *self) 
{
    char *str;
    uint32_t length;
    
    // Desempaqueto el tamanio del string y luego el string
    buffer_read(self, &length, sizeof(length));
    str = malloc(length);
    buffer_read(self, str, length);
    
    return str;
}

//anterior


// #include "buffer.h"
// // #include "paquete.h"

// t_buffer *buffer_create(void) 
// {
//     // Creo y seteo las variables del buffer
//     t_buffer *self = malloc(sizeof(*self));
//     self->size = 0;
//     self->offset = 0;
//     self->stream = NULL;
    
//     return self;
// }

// void buffer_destroy (t_buffer *self) 
// {
//     free(self->stream);
//     free(self);

//     return;
// }

// void buffer_add(t_buffer *self, void *streamToAdd, int size) 
// {
//     // Reservo memoria para alojar el nuevo stream, copio  y actualizo la informacion necesaria
//     self->stream = realloc (self->stream, self->size + size);
//     memcpy (self->stream + self->size, streamToAdd, size);
//     self->size += size;

//     return;
// }

// t_buffer *buffer_read(t_buffer *self, void *dest, int size, t_log* logger) 
// {
//     // Chequeo que me hayan pasado un buffer correctamente
//     if (self->stream == NULL || self->size == 0) {
//         log_error(logger, "Error en el desempaquetado del buffer"); 
//         exit(-1);
//     }
    
//     // Desempaqueto la informacion y actualizo el tamano del buffer
//     memcpy(dest, self->stream, size);
//     self->size -= size;

//     // Copio la proxima informacion a desempaquetar al puntero stream
//     // Y reduzco la nueva memoria reservada al nuevo tamanio
//     memmove(self->stream, self->stream + size, self->size);
//     self->stream = realloc(self->stream, self->size);

//     return self;
// }

// void buffer_add_string(t_buffer *self, char *stringToAdd) 
// {
//     uint32_t length = strlen(stringToAdd) + 1;
    
//     // Empaqueto el tamanio del string
//     buffer_add(self, &length, sizeof(length));
//     self->stream = realloc(self->stream, self->size + length);
//     // Empaqueto el string
//     memcpy(self->stream + self->size, stringToAdd, length);
//     self->size += length;

//     return;
// }

// char *buffer_read_string(t_buffer *self, t_log* logger) 
// {
//     char *str;
//     uint32_t length;
    
//     // Desempaqueto el tamanio del string y luego el string
//     buffer_read(self, &length, sizeof(length), logger);
//     str = malloc(length);
//     buffer_read(self, str, length, logger);
    
//     return str;
// }

