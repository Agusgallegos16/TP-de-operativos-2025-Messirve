#ifndef UTILS_BUFFER_H_
#define UTILS_BUFFER_H_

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
#include <protocols/protocolo.h>

typedef struct {
    uint32_t size; // Tamaño 
    uint32_t offset; // Desplazamiento dentro del payload
    void* stream; // Payload
} t_buffer;

/**
 * @brief Crea un buffer vacío con un tamaño inicial dado y offset en 0.
 * 
 * @param size Tamaño inicial del buffer en bytes.
 * @return Puntero al buffer creado.
 */
t_buffer *buffer_create(void);

/**
 * @brief Libera la memoria asociada a un buffer.
 * 
 * @param buffer Puntero al buffer a liberar.
 */
void buffer_destroy(t_buffer *buffer);

/**
 * @brief Agrega un bloque de datos al buffer en la posición actual y avanza el offset.
 * 
 * @param buffer Puntero al buffer.
 * @param data Puntero al bloque de datos a copiar.
 * @param size Cantidad de bytes a agregar.
 */
void buffer_add(t_buffer *buffer, void *data, int size);

/**
 * @brief Lee un bloque de datos desde el buffer y avanza el offset.
 * 
 * @param buffer Puntero al buffer.
 * @param dest Dirección donde se guardarán los datos leídos.
 * @param size Cantidad de bytes a leer.
 */

t_buffer *buffer_read(t_buffer *self, void *dest, int size);

void buffer_add_string(t_buffer *self, char *stringToAdd);

char *buffer_read_string(t_buffer *self);



#endif

//anterior

// #ifndef BUFFER_H
// #define BUFFER_H

// #include <utils/common-utils.h>
// #include <stdlib.h>
// #include <stdio.h>
// #include <commons/log.h>
// #include <commons/string.h>
// #include <commons/config.h>
// #include <commons/collections/list.h>
// #include <commons/collections/dictionary.h>
// #include <commons/collections/queue.h>
// #include <commons/bitarray.h>
// #include <commons/temporal.h>
// #include <commons/process.h>
// #include <commons/memory.h>
// #include <commons/error.h>
// #include <commons/txt.h>
// #include <commons/log.h>
// #include <string.h>
// #include <unistd.h>
// #include <netdb.h>
// #include <netinet/in.h>
// #include <sys/socket.h>
// #include <sys/types.h>
// #include <protocols/protocolo.h>


// typedef struct {
//     uint32_t size; // Tamaño 
//     uint32_t offset; // Desplazamiento dentro del payload
//     void* stream; // Payload
// } t_buffer;
// /**
//  * @brief Crea un buffer vacío con un tamaño inicial dado y offset en 0.
//  * 
//  * @param size Tamaño inicial del buffer en bytes.
//  * @return Puntero al buffer creado.
//  */

// t_buffer *buffer_create(void);

// /**
//  * @brief Libera la memoria asociada a un buffer.
//  * 
//  * @param buffer Puntero al buffer a liberar.
//  */


// void buffer_destroy(t_buffer *buffer);

// /**
//  * @brief Agrega un bloque de datos al buffer en la posición actual y avanza el offset.
//  * 
//  * @param buffer Puntero al buffer.
//  * @param data Puntero al bloque de datos a copiar.
//  * @param size Cantidad de bytes a agregar.
//  */


// void buffer_add(t_buffer *self, void *streamToAdd, int size);

// /**
//  * @brief Lee un bloque de datos desde el buffer y avanza el offset.
//  * 
//  * @param buffer Puntero al buffer.
//  * @param data Dirección donde se guardarán los datos leídos.
//  * @param size Cantidad de bytes a leer.
//  */


// t_buffer *buffer_read(t_buffer *self, void *dest, int size, t_log* logger);


// void buffer_add_string(t_buffer *self, char *stringToAdd);

// char *buffer_read_string(t_buffer *self, t_log* logger);



// #endif
