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

t_buffer* buffer_recibir(int socket_fd)
{
    t_buffer* buffer = buffer_create();

    //primer recibimos el tamaño del paquete
    int bytes_recibidos = recv(socket_fd, &(buffer->size), sizeof(uint32_t), 0;
    if(bytes_recibidos <= 0)
    {
        buffer_destroy(buffer);
        return NULL;    //desconectado o error
    }

    //ahora recibimos el paquete completo
    buffer->stream = malloc(buffer->size);
    bytes_recibidos = recv(socket_fd, buffer->stream, buffer->size, MSG_WAITALL);
    if(bytes_recibidos <= 0)
    {
        buffer_destroy(buffer);
        return NULL;
    }

    return buffer;
}

int buffer_enviar(t_buffer* buffer, int socket_fd)
{
    //enviamos el tamaño
    int bytes_enviados = send(socket_fd, &(buffer->size), sizeof(uint32_t), 0);
    
    if(bytes_enviados <= 0) return -1;

    //enviamos el paquete
    bytes_enviados = send(socket_fd, buffer->stream, buffer->size, 0);
    if (bytes_enviados <= 0) return -1;

    return 0;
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

