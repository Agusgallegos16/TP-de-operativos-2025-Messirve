/*

#ifndef BUFFER_H
#define BUFFER_H

#include <utils/common-utils.h>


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
/*
t_buffer *buffer_create(void);

/**
 * @brief Libera la memoria asociada a un buffer.
 * 
 * @param buffer Puntero al buffer a liberar.
 */
/*

void buffer_destroy(t_buffer *buffer);

/**
 * @brief Agrega un bloque de datos al buffer en la posición actual y avanza el offset.
 * 
 * @param buffer Puntero al buffer.
 * @param data Puntero al bloque de datos a copiar.
 * @param size Cantidad de bytes a agregar.
 */

/*
void buffer_add(t_buffer *self, void *streamToAdd, int size);

/**
 * @brief Lee un bloque de datos desde el buffer y avanza el offset.
 * 
 * @param buffer Puntero al buffer.
 * @param data Dirección donde se guardarán los datos leídos.
 * @param size Cantidad de bytes a leer.
 */

/*
t_buffer *buffer_read(t_buffer *self, void *dest, int size, t_log* logger);


void buffer_add_string(t_buffer *self, char *stringToAdd);

char *buffer_read_string(t_buffer *self, t_log* logger);



#endif
*/