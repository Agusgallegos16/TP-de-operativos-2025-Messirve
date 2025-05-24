
#ifndef CICLOINSTRUCCION_H
#define CICLOINSTRUCCION_H

#include <serializacion/paquete.h>
#include <serializacion/buffer.h>
#include <utils/common-utils.h>
#include <serializacion/serializar.h>
#include "peticioneskernel.h"


// ====== Estructuras para los argumentos de cada instruccion ======
typedef struct {
    char* nombre;
    void* argumentos;
} t_instruccion;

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



t_pcb* recibir_instruccion_kernel(int socket);

t_header* buscar_proxima_instruccion(t_pcb* pcb, int socket_memoria);

bool ejecutar_siguiente_instruccion(t_header* header, t_pcb* pcb, int socket_memoria, t_log* logger, int socket_kernel);


#endif