#ifndef INSTRUCCIONES_H
#define INSTRUCCIONES_H


#include <serializacion/paquete.h>
#include <serializacion/buffer.h>
#include <utils/common-utils.h>
#include <serializacion/serializar.h>
#include "mmu.h"
#include "cache.h"
#include "tlb.h"
#include "main.h"

// ====== Estructuras para los argumentos de cada instruccion ======

// NOOP, EXIT, DUMP_MEMORY no tienen args, usar NULL.

typedef struct {
    uint32_t direccion;
    char* valor;
} argsWRITE;

typedef struct {
    uint32_t direccion;
    uint32_t size;
} argsREAD;

typedef struct {
    uint32_t direccion;
} argsGOTO;

typedef struct {
    char* dispositivo;
    uint32_t tiempo;
} argsIO;

typedef struct {
    char* nombre_proceso;
    uint32_t tamanio;
} argsINIT_PROC;



/**
 * Deserializa una instrucción WRITE desde un buffer.
 * @param buffer Buffer recibido por socket con la información serializada.
 * @return Puntero a una estructura ArgsWRITE con los datos deserializados.
 */
argsWRITE* deserializar_write(t_buffer* buffer);

/**
 * Deserializa una instrucción READ desde un buffer.
 * @param buffer Buffer recibido por socket con la información serializada.
 * @return Puntero a una estructura ArgsREAD con los datos deserializados.
 */
argsREAD* deserializar_read(t_buffer* buffer);

/**
 * Deserializa una instrucción GOTO desde un buffer.
 * @param buffer Buffer recibido por socket con la información serializada.
 * @return Puntero a una estructura ArgsGOTO con los datos deserializados.
 */
argsGOTO* deserializar_goto(t_buffer* buffer);

/**
 * Deserializa una instrucción IO desde un buffer.
 * @param buffer Buffer recibido por socket con la información serializada.
 * @return Puntero a una estructura ArgsIO con los datos deserializados.
 */
argsIO* deserializar_io(t_buffer* buffer);

/**
 * Deserializa una instrucción INIT_PROC desde un buffer.
 * @param buffer Buffer recibido por socket con la información serializada.
 * @return Puntero a una estructura ArgsINIT_PROC con los datos deserializados.
 */
argsINIT_PROC* deserializar_init_proc(t_buffer* buffer);

// ====== Funciones para ejecutar instrucciones ======

void ejecutar_write(argsWRITE* args, t_log* logger, int socket_memoria, t_pcb* pcb);

void ejecutar_read(argsREAD* args, t_log* logger, int socket_memoria, t_pcb* pcb);

void ejecutar_goto(argsGOTO* args, t_pcb* pcb);

void ejecutar_io(argsIO* args, int socket_kernel);

void ejecutar_init_proc(argsINIT_PROC* args,int socket_kernel);

void ejecutar_dump_memory(int socket_kernel);

void ejecutar_exit(int socket_kernel);

char* solicitar_lectura_memoria(int socket_memoria, uint32_t direccion_fisica, uint32_t size);

#endif
