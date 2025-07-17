#ifndef INSTRUCCIONES_H
#define INSTRUCCIONES_H


#include <serializacion/paquete.h>
#include <serializacion/buffer.h>
#include <utils/common-utils.h>
#include <string.h>
#include <stdbool.h>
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


argsWRITE* deserializar_write(t_buffer* buffer);
argsREAD* deserializar_read(t_buffer* buffer);
argsGOTO* deserializar_goto(t_buffer* buffer);
argsIO* deserializar_io(t_buffer* buffer);
argsINIT_PROC* deserializar_init_proc(t_buffer* buffer);

// ====== Funciones para ejecutar instrucciones ======

void ejecutar_noop();
void ejecutar_write(argsWRITE* args, t_log* logger, t_pcb* pcb);
void ejecutar_read(argsREAD* args, t_log* logger, t_pcb* pcb);
void ejecutar_goto(argsGOTO* args, t_pcb* pcb);
void ejecutar_io(argsIO* args, t_pcb* pcb);
void ejecutar_init_proc(argsINIT_PROC* args,t_pcb* pcb);
void ejecutar_dump_memory(t_pcb* pcb);
void ejecutar_exit(t_pcb* pcb);

char* solicitar_lectura_memoria(uint32_t direccion_fisica, uint32_t size);
void copiar_subcadena_pagina(const char* pagina, size_t desplazamiento, size_t tamaño, 
                            char* buffer_salida, size_t buffer_size);


#endif
