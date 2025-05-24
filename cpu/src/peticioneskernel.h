
#ifndef PETICIONESKERNEL_H
#define PETICIONESKERNEL_H

#include <serializacion/paquete.h>
#include <serializacion/buffer.h>
#include <utils/common-utils.h>
#include <serializacion/serializar.h>
#include "interrupciones.h"

typedef struct {
    t_header nombre;
    void* argumentos;
} t_instruccion;

atender_peticiones_kernel(int socket_kernel, int socket_interrupt, int socket_memoria, t_log* logger);

// typedef struct {
//     int header;
//     int pid;
//     int pc;
// } t_instruccion;

#endif