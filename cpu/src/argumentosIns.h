#ifndef ARGUMENTOS_INS_H
#define ARGUMENTOS_INS_H

#include <serializacion/paquete.h>
#include <serializacion/buffer.h>
#include <utils/common-utils.h>
#include <serializacion/serializar.h>
#include <cicloInstruccion.h>


// ====== Estructuras para los argumentos de cada instruccion ======

// NOOP, EXIT, DUMP_MEMORY no tienen args, usar NULL.

typedef struct {
    uint32_t direccion;
    char* valor;
} ArgsWRITE;

typedef struct {
    uint32_t direccion;
    uint32_t size;
} ArgsREAD;

typedef struct {
    uint32_t direccion;
} ArgsGOTO;

typedef struct {
    char* dispositivo;
    uint32_t tiempo;
} ArgsIO;

typedef struct {
    char* nombre_proceso;
    uint32_t tamanio;
} ArgsINIT_PROC;



/**
 * Deserializa una instrucción WRITE desde un buffer.
 * @param buffer Buffer recibido por socket con la información serializada.
 * @return Puntero a una estructura ArgsWRITE con los datos deserializados.
 */
ArgsWRITE* deserializar_write(t_buffer* buffer);

/**
 * Deserializa una instrucción READ desde un buffer.
 * @param buffer Buffer recibido por socket con la información serializada.
 * @return Puntero a una estructura ArgsREAD con los datos deserializados.
 */
ArgsREAD* deserializar_read(t_buffer* buffer);

/**
 * Deserializa una instrucción GOTO desde un buffer.
 * @param buffer Buffer recibido por socket con la información serializada.
 * @return Puntero a una estructura ArgsGOTO con los datos deserializados.
 */
ArgsGOTO* deserializar_goto(t_buffer* buffer);

/**
 * Deserializa una instrucción IO desde un buffer.
 * @param buffer Buffer recibido por socket con la información serializada.
 * @return Puntero a una estructura ArgsIO con los datos deserializados.
 */
ArgsIO* deserializar_io(t_buffer* buffer);

/**
 * Deserializa una instrucción INIT_PROC desde un buffer.
 * @param buffer Buffer recibido por socket con la información serializada.
 * @return Puntero a una estructura ArgsINIT_PROC con los datos deserializados.
 */
ArgsINIT_PROC* deserializar_init_proc(t_buffer* buffer);


#endif